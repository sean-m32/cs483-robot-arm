#include <iostream>
#include <stdlib.h>
#include <cstring>
#include <csignal>
#include <cmath>
#include <unistd.h>
#include <algorithm>
#include <thread>
#include <chrono>
#include <mutex>
#include <unordered_set>

#define CROW_ENFORCE_WS_SPEC
#include "crow.h"

#include "i2c_driver.hh"
#include "util.hh"
#include "arm/robot_arm.hh"
#include "movement/movement_util.hh"
#include "color_shape_detector/arm_bridge.hpp"


RobotArm arm(I2CDriver());
bool sigint_caught = false;

void handle_sigint(int sig) {
  sigint_caught = true;
  std::cout << "Signal " << strsignal(sig) << " caught. Exiting..." << std::endl;
  arm.interrupt();
}

int main(int argc, char** argv) {
  signal(SIGINT, handle_sigint);

  sleep(3);

  // Start at some home position overlooking workspace 
  arm.moveToHomePosition(false);

  crow::SimpleApp app;
  app.websocket_tcp_nodelay(true);
  std::mutex mutex;
  std::unordered_set<crow::websocket::connection*> users;

  CROW_WEBSOCKET_ROUTE(app, "/ws")
    .onaccept([](const crow::request& req, void** userdata) { return true; })
    .onopen([&](crow::websocket::connection& conn) {
      std::lock_guard<std::mutex> lock(mutex);
      users.insert(&conn);
    })
    .onmessage([&](crow::websocket::connection& conn, const std::string& data, bool is_binary) {
      if (is_binary) conn.send_binary(data);
      else conn.send_text("Echo: " + data);
    })
    .onerror([](crow::websocket::connection& conn, const std::string& err) {
      CROW_LOG_ERROR << "WebSocket error: " << err;
    })
    .onclose([&](crow::websocket::connection& conn, const std::string& reason, uint16_t code) {
      std::lock_guard<std::mutex> lock(mutex);
      users.erase(&conn);
    })

  app.port(18000).multithreaded().run();

  // csd_bridge::DetectionReceiver ros(argc, argv);
  // std::vector<csd_bridge::Object> objs;
  // csd_bridge::Object object;
  // Position detect_pose;
  // bool found = false;

  return 0;
}
