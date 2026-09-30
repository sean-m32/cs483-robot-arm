#pragma once

#include <iostream>
#include <cstdint>
#include <queue>
#include <memory>
#include <mutex>
#include <thread>
#include "types.hh"

#define I2C_BUS "/dev/i2c-1"
#define I2C_ADDR 0x15

#define I2C_OK 0x0
#define I2C_FAIL_BIT 0x8000
#define I2C_IS_OK(x) ( ((x) & I2C_FAIL_BIT) == 0 )
#define I2C_IS_FAIL(x) ( (x) & I2C_FAIL_BIT )

class I2CDriver {
 public:
  I2CDriver();
  ~I2CDriver();
  void submit_message(I2CMessage);
  Position get_current_position();

 private:
  int i2c_fd;
  std::thread write_thread;
  std::thread read_thread;
  std::queue<I2CMessage> queue;

  Position current_position;
  std::mutex current_position_mutex;
  std::mutex i2c_bus_mutex;

  int write(void* src, int bytes);
  int read(uint8_t id, void* dst);

  void submission_loop();
  void read_loop();
};
