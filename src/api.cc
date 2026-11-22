#include "crow.h"
#include "arm/robot_arm.hh"
#include <mutex>
#include <string>
#include <atomic>
#include <cmath>
#include <thread>
#include <unistd.h>

#ifndef M_TO_IN
#define M_TO_IN 39.37
#endif
#ifndef MAX_REACH
#define MAX_REACH 12.0
#endif
#ifndef CAM_ALONG
#define CAM_ALONG (WRIST_LENGTH - 3)
#endif
#ifndef CAM_UP
#define CAM_UP 1.0
#endif

static double toRad(double deg) { return deg * M_PI / 180.0; }

I2CDriver driver;

//this was copied from main.cc
static void cameraToArm(const Position& q, double cx, double cy, double cz,
                        double& X, double& Y, double& Z) {
  double a1 = toRad(180 - q.angle_2);       // upper arm
  double a2 = a1 + toRad(90 - q.angle_3);   // forearm
  double p  = a2 + toRad(90 - q.angle_4);   // claw / optical axis

  double ur = cos(p),  uh = sin(p);         // along the claw
  double nr = -sin(p), nh = cos(p);         // "top" of the claw (= image up)

  double r_cam = UPPER_ARM_LENGTH * cos(a1) + FOREARM_LENGTH * cos(a2) + CAM_ALONG * ur + CAM_UP * nr;
  double h_cam = UPPER_ARM_LENGTH * sin(a1) + FOREARM_LENGTH * sin(a2) + CAM_ALONG * uh + CAM_UP * nh;

  cx *= M_TO_IN;
  cy *= M_TO_IN;
  cz *= M_TO_IN;
  double r   = r_cam + cz * ur - cy * nr;
  double h   = h_cam + cz * uh - cy * nh;
  double lat = cx;

  double psi = toRad(180 - q.angle_1);
  X = r * sin(psi) + lat * cos(psi);
  Z = r * cos(psi) - lat * sin(psi);
  Y = h;
}

int main() {
  RobotArm arm(driver); 
  crow::SimpleApp app;

  std::mutex armMutex;
  double poseX = 0, poseY = 0, poseZ = 0;
  std::string state = "idle";
  std::string gripper = "open";
  std::atomic<bool> estopped{false};

  std::atomic<bool> sorting{false};
  std::mutex connMutex;
  crow::websocket::connection* client = nullptr;

  // Send to the browser safely from any thread, even if it disconnected
  auto broadcast = [&](const std::string& text) {
    std::lock_guard<std::mutex> l(connMutex);
    if (client) client->send_text(text);
  };

  auto makeStatus = [&]() {
    crow::json::wvalue s;
    s["type"] = "status";
    s["state"] = estopped ? "stopped" : state;
    s["pose"]["x"] = poseX;
    s["pose"]["y"] = poseY;
    s["pose"]["z"] = poseZ;
    s["gripper"] = gripper;
    return s.dump();
  };

  //WebSocket endpoint at ws://<pi-ip>:18080/robot-control
  CROW_WEBSOCKET_ROUTE(app, "/robot-control")
    .onopen([&](crow::websocket::connection& conn) {
      { std::lock_guard<std::mutex> l(connMutex); client = &conn; }
      CROW_LOG_INFO << "React UI connected to the robot arm!";
      std::lock_guard<std::mutex> lock(armMutex);
      conn.send_text(makeStatus());
    })
    .onclose([&](crow::websocket::connection& conn, const std::string& reason, uint16_t code) {
       { std::lock_guard<std::mutex> l(connMutex); if (client == &conn) client = nullptr; }
       CROW_LOG_INFO << "UI disconnected.";
       // safety_stop_arm();
    })
    .onmessage([&](crow::websocket::connection& conn, const std::string& data, bool is_binary) {
        auto msg = crow::json::load(data);
        if (!msg) return;
        std::string type = msg["type"].s();

        if (type == "heartbeat") return;

        if (type == "estop") {
            estopped = true;
            driver.set_interrupted();
            CROW_LOG_WARNING << "!!! E-STOP !!!";
            conn.send_text(makeStatus());
            return;
        }

        if (estopped) {
            conn.send_text(R"({"type":"error","message":"E-STOP active, restart crow_arm"})");
            return;
        }
        
        //might need to delete later idk
        if (type == "sort") {
            if (sorting) {
                conn.send_text(R"({"type":"error","message":"already sorting"})");
                return;
            }
            double cx = msg["x"].d(), cy = msg["y"].d(), cz = msg["z"].d();
            std::string color = msg["color"].s();
            sorting = true;

            std::thread([&, cx, cy, cz, color]() {
                std::lock_guard<std::mutex> lock(armMutex);

                auto stop = [&]() { if (estopped) { sorting = false; return true; } return false; };
                auto fail = [&](const char* m) {
                    broadcast(std::string(R"({"type":"error","message":")") + m + "\"}");
                    state = "idle"; broadcast(makeStatus()); sorting = false;
                };

                Position detect_pose = driver.get_current_position();
                double X, Y, Z;
                cameraToArm(detect_pose, cx, cy, cz, X, Y, Z);
                CROW_LOG_INFO << "SORT " << color << " -> (" << X << ", " << Y << ", " << Z << ")";
                if (std::hypot(X, Z) > MAX_REACH) return fail("object out of reach");

                state = "sorting"; broadcast(makeStatus());
                if (!arm.motionPlanning(X, Y, Z)) return fail("object position unreachable");
                sleep(1);                                            if (stop()) return;
                arm.closeClaw(); gripper = "closed"; broadcast(makeStatus());
                sleep(1);                                            if (stop()) return;
                arm.moveSegment(4, driver.get_current_position().angle_4 - 60);
                sleep(1);
                arm.moveToHomePosition(false);                       if (stop()) return;
                if (color == "red") arm.motionPlanning(0, -3, 5);
                else                arm.motionPlanning(0, -3, -5);
                sleep(1);                                            if (stop()) return;
                arm.openClaw(); gripper = "open"; broadcast(makeStatus());
                sleep(1);                                            if (stop()) return;
                arm.moveToHomePosition(false);
                sleep(3);
                poseX = 5.07; poseY = -0.97; poseZ = 0;
                state = "idle"; broadcast(makeStatus());
                sorting = false;
            }).detach();
            return;
        }

        std::lock_guard<std::mutex> lock(armMutex);

        if (type == "move") {
            double x = msg["x"].d();
            double y = msg["y"].d();
            double z = msg["z"].d();
            state = "moving";
            conn.send_text(makeStatus());
            if (!arm.motionPlanning(x, y, z)){
                conn.send_text(R"({"type":"error","message":"position unreachable"})");
            }else{
                poseX = x;
                poseY = y;
                poseZ = z;
                CROW_LOG_INFO << "MOVE -> " << poseX << ", " << poseY << ", " << poseZ;
            }
            state = "idle";
            conn.send_text(makeStatus());
        }
        else if (type == "home") {
            state = "moving";
            conn.send_text(makeStatus());
            arm.moveToHomePosition();
            poseX = 5.07;
            poseY = -0.97;
            poseZ = 0;
            gripper = "open";
            CROW_LOG_INFO << "HOME";
            state = "idle";
            conn.send_text(makeStatus());
        }
        else if (type == "gripper") {
            bool open = msg["open"].b();
            state = "moving";
            conn.send_text(makeStatus());
            if (open) arm.openClaw(); else arm.closeClaw();
            gripper = open ? "open" : "closed";
            CROW_LOG_INFO << "GRIPPER -> " << gripper;
            state = "idle";
            conn.send_text(makeStatus());
        }else{
            conn.send_text(R"({"type":"error","message":"unknown command"})");
        }
    });
  app.port(18080).multithreaded().run();
}
