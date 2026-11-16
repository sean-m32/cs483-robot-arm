#include "crow.h"

int main() {
  crow::SimpleApp app;

  // Define a WebSocket endpoint at ws://<pi-ip>:18080/robot-control
  CROW_WEBSOCKET_ROUTE(app, "/robot-control")
    .onopen([&](crow::websocket::connection& conn) {
      CROW_LOG_INFO << "React UI connected to the robot arm!";
    })
    .onclose([&](crow::websocket::connection& conn, const std::string& reason, uint16_t code) {
       CROW_LOG_INFO << "UI disconnected. Triggering safety slowdown...";
       // safety_stop_arm();
    })
    .onmessage([&](crow::websocket::connection& conn, const std::string& data, bool is_binary) {
    CROW_LOG_INFO << "Received movement coordinates: " << data;
    conn.send_text(data);   // echo back so the browser can confirm the round trip
    });

  app.port(18080).multithreaded().run();
}