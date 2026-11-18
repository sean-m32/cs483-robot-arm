#include "crow.h"
#include "arm/robot_arm.hh"
#include <mutex>
#include <string>
#include <atomic>

I2CDriver driver;

int main() {
  RobotArm arm(driver); 
  crow::SimpleApp app;

  std::mutex armMutex;
  double poseX = 0, poseY = 0, poseZ = 0;
  std::string state = "idle";
  std::string gripper = "open";
  std::atomic<bool> estopped{false};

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
      CROW_LOG_INFO << "React UI connected to the robot arm!";
      std::lock_guard<std::mutex> lock(armMutex);
      conn.send_text(makeStatus());
    })
    .onclose([&](crow::websocket::connection& conn, const std::string& reason, uint16_t code) {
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