/**
 * @file i2c_driver.hh
 * @brief Declares class for I2CDriver
 */

#pragma once

#include <iostream>
#include <cstdint>
#include <atomic>
#include <queue>
#include <memory>
#include <mutex>
#include <thread>

#include "types.hh"

#define I2C_BUS "/dev/i2c-1"
#define I2C_ADDR 0x15

/**
 * @brief Class declaration for an I2C driver for Dofbot smart servos
 * Implementation is multithreaded: this class maintains two threads, one for continually reading and updating the position of the arm,
 * and one for continually writing messages from a queue to the servos.
 */
class I2CDriver {
 public:
  /**
   * @brief Constructs a new I2CDriver object
   */
  I2CDriver();

  /**
   * @brief Cleanup for an I2CDriver object
   */
  ~I2CDriver();

  /**
   * @brief Message submission function for sending data to the servos
   */
  void submit_message(const I2CMessage& msg);

  /**
   * @brief Retrieve most recent position readings
   * @returns Position struct with angle readings for all 6 servos
   */
  Position get_current_position();

  /**
   * @brief Interrupt control flow
   * @note Only used for cleanup upon termination
   */
  void set_interrupted();

 private:
  /**
   * @brief File descriptor for I2C bus
   */
  int i2c_fd;

  /**
   * @brief Thread object for write thread
   */
  std::thread write_thread;

  /**
   * @brief Thread object for read thread
   */
  std::thread read_thread;

  /**
   * @brief Message queue for write thread
   */
  std::queue<I2CMessage> msg_queue;

  /**
   * @brief Most recent position data
   */
  Position current_position;

  /**
   * @brief Mutex protecting current_position
   */
  std::mutex current_position_mutex;

  /**
   * @brief Mutex protecting I2C bus
   */
  std::mutex i2c_bus_mutex;

  /**
   * @brief Mutex protecting msg_queue
   */
  std::mutex queue_mutex;

  /**
   * @brief Control variable keeping the read/write threads running (only changed on E-Stop or program termination)
   */
  std::atomic<bool> interrupted;

  /**
   * @brief Function that directly performs writes to the bus
   * @note You MUST acquire the i2c_bus_mutex before calling this function
   * @returns Number of bytes written to the bus
   */
  int write(void* src, int bytes);

  /**
   * @brief Function that directly performs reads from the bus
   * @note You MUST acquire the i2c_bus_mutex before calling this function
   * @returns Number of bytes read from the bus
   */
  int read(uint8_t id, void* dst);

  /**
   * @brief Loop for thread writing messages to servos
   */
  void write_loop();

  /**
   * @brief Loop for thread reading data from servos
   */
  void read_loop();
};
