#include "crow.h"
#include <mutex>
#include <string>

int main() {
  crow::SimpleApp app;

  std::mutex armMutex;
  double poseX = 0.0, poseY = 0.0, poseZ = 0.20; 
  //I need to change this (above) to the actual starting pose of the arm
  std::string state = "idle"; //waiting for further instruction
  // std::string gripper = "open"; //tbh idk if I need this or not but I put it here just in case

  auto makeStatus = [&]() {
    crow::json::wvalue s;
    s["type"] = "status";
    s["state"] = state;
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
      std::lock_guard<std::mutex> lock(armMutex);

      auto msg = crow::json::load(data);
      if (!msg || !msg.has("type")) {
        conn.send_text(R"({"type":"error","message":"invalid JSON or missing type"})");
        return;
      }

      std::string type = msg["type"].s();

      if (type == "move") {
        poseX = msg["x"].d();
        poseY = msg["y"].d();
        poseZ = msg["z"].d();
        CROW_LOG_INFO << "MOVE -> " << poseX << ", " << poseY << ", " << poseZ;
        state = "idle";
        conn.send_text(makeStatus());
      }
      else if (type == "home") {
        poseX = 0.0;
        poseY = 0.0;
        poseZ = 0.20;
        CROW_LOG_INFO << "HOME";
        state = "idle";
        conn.send_text(makeStatus());
      }
      // else if (type == "gripper") {
      //   bool open = msg["open"].b();
      //   gripper = open ? "open" : "closed";
      //   CROW_LOG_INFO << "GRIPPER -> " << gripper;
      //   conn.send_text(makeStatus());
      // }
      else if (type == "estop") {
        CROW_LOG_WARNING << "!!! E-STOP !!!";
        state = "stopped";
        conn.send_text(makeStatus());
      }
      else if (type == "heartbeat") {}
      else {
        conn.send_text(R"({"type":"error","message":"unknown type"})");
      }
    });
  app.port(18080).multithreaded().run();
}