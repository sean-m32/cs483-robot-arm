#include "crow.h"
#include "arm/robot_arm.hh"
#include <mutex>
#include <string>
#include <atomic>
#include <cmath>
#include <thread>
#include <unistd.h>
#include <sstream>
#include <iomanip>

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

#define CLAW_OPEN_ANGLE    31.0//from RobotArm::openClaw()
#define CLAW_CLOSED_ANGLE 138.0//from RobotArm::closeClaw()
#define CLAW_TOLERANCE      2.0

static double toRad(double deg) { return deg * M_PI / 180.0; }

I2CDriver driver;

static std::string f2(double v) {
  std::ostringstream s; s << std::fixed << std::setprecision(2) << v; return s.str();
}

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

  auto logCmd = [&](const std::string& m) {
    CROW_LOG_INFO << m;
    crow::json::wvalue j;
    j["type"] = "log";
    j["message"] = m;      // wvalue handles escaping quotes etc.
    broadcast(j.dump());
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
        
        if (type == "sort") {
            if (sorting) {
                conn.send_text(R"({"type":"error","message":"already sorting"})");
                return;
            }
            double cx = msg["x"].d(), cy = msg["y"].d(), cz = msg["z"].d();
            std::string color = msg["color"].s();

            std::string bucket = msg.has("bucket") ? std::string(msg["bucket"].s())
                                                   : (color == "red" ? "left" : "right");
            if (bucket != "left" && bucket != "right") bucket = "right";
            sorting = true;

            std::thread([&, cx, cy, cz, color, bucket]() {
                std::lock_guard<std::mutex> lock(armMutex);

                auto stop = [&]() { if (estopped) { sorting = false; return true; } return false; };
                auto fail = [&](const char* m) {
                    broadcast(std::string(R"({"type":"error","message":")") + m + "\"}");
                    state = "idle"; broadcast(makeStatus()); sorting = false;
                };

                Position detect_pose = driver.get_current_position();
                double X, Y, Z;
                cameraToArm(detect_pose, cx, cy, cz, X, Y, Z);
                logCmd("SORT " + color + " -> " + bucket + " bucket (" + f2(X) + ", " + f2(Y) + ", " + f2(Z) + ")");
                if (std::hypot(X, Z) > MAX_REACH) return fail("object out of reach");

                state = "sorting"; broadcast(makeStatus());
                logCmd("motionPlanning(" + f2(X) + ", " + f2(Y) + ", " + f2(Z) + ")");
                if (!arm.motionPlanning(X, Y, Z)) return fail("object position unreachable");
                sleep(3);                                            if (stop()) return;

                logCmd("closeClaw()");
                arm.closeClaw(); gripper = "closed"; broadcast(makeStatus());
                sleep(1);                                            if (stop()) return;
                double grab = arm.readCurrentAngles().angle_6;
                logCmd("claw angle after grab = " + f2(grab));
                if (std::fabs(grab - CLAW_CLOSED_ANGLE) <= CLAW_TOLERANCE) {
                    arm.openClaw(); gripper = "open";
                    arm.moveToHomePosition(false);
                    sleep(3);
                    return fail("missed the object: claw closed on nothing");
                }

                logCmd("moveSegment(4, angle_4 - 60)");
                arm.moveSegment(4, driver.get_current_position().angle_4 - 60);
                sleep(1);
                logCmd("moveToHomePosition()");
                arm.moveToHomePosition(false);                 if (stop()) return;
                logCmd(bucket == "left" ? "motionPlanning(0, -3, 5)" : "motionPlanning(0, -3, -5)");
                if (bucket == "left") arm.motionPlanning(0, -3, 5);
                else                  arm.motionPlanning(0, -3, -5);
                sleep(1);                                            if (stop()) return;

                logCmd("openClaw()");
                arm.openClaw(); gripper = "open"; broadcast(makeStatus());
                sleep(1);                                            if (stop()) return;
                double drop = arm.readCurrentAngles().angle_6;
                logCmd("claw angle after drop = " + f2(drop));
                if (std::fabs(drop - CLAW_OPEN_ANGLE) > CLAW_TOLERANCE) {
                    return fail("claw did not open: object may not have been dropped");
                }

                logCmd("moveToHomePosition()");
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
            logCmd("motionPlanning(" + f2(x) + ", " + f2(y) + ", " + f2(z) + ")");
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
            logCmd("moveToHomePosition()");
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
            logCmd(open ? "openClaw()" : "closeClaw()");
            if (open) arm.openClaw(); else arm.closeClaw();
            gripper = open ? "open" : "closed";
            logCmd("claw angle = " + f2(arm.readCurrentAngles().angle_6));
            state = "idle";
            conn.send_text(makeStatus());
        }else{
            conn.send_text(R"({"type":"error","message":"unknown command"})");
        }
    });
  app.port(18080).multithreaded().run();
}