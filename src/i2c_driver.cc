#include <linux/i2c-dev.h>
#include <iostream>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>

#include "i2c_driver.hh"
#include "util.hh"
#include "movement/movement_util.hh"

static double to_servo_frame(uint8_t servo_id, double angle) {/*{{{*/
  // if (servo_id == 2) return (ANGLE_MIN + ANGLE_MAX) - angle;
  return angle;
}/*}}}*/

I2CDriver::I2CDriver()/*{{{*/
      : current_position({0.0, 0.0, 0.0, 0.0, 0.0, 0.0}),
        interrupted(false) {
  i2c_fd = open(I2C_BUS, O_RDWR);
  if (i2c_fd < 0) {
    std::cerr << "Failed to open I2C bus: " << errno << " " << strerror(errno) << "." << std::endl;
    exit(1);
  }

  if (ioctl(i2c_fd, I2C_SLAVE, I2C_ADDR) < 0) {
    std::cerr << "Failed to acquire bus access/communicate with slave." << std::endl;
    close(i2c_fd);
    exit(2);
  }

  write_thread = std::thread(&I2CDriver::write_loop, this);
  read_thread = std::thread(&I2CDriver::read_loop, this);
} /*}}}*/

I2CDriver::~I2CDriver() {/*{{{*/
  this->interrupted = true; // stop both threads

  // clean up threads
  if (read_thread.joinable()) read_thread.join();
  if (write_thread.joinable()) write_thread.join();

  // close i2c bus
  std::cout << "Closing FD " << i2c_fd << std::endl;
  close(i2c_fd);
}/*}}}*/

int I2CDriver::write(void* src, int bytes) {/*{{{*/
  // Use write() syscall on the i2c file descriptor
  int bytes_written = ::write(i2c_fd, src, bytes);
  if (bytes_written != bytes) {
    std::cerr << "Failed to write to the I2C bus." << std::endl;
  }
  return bytes_written;
}/*}}}*/

int I2CDriver::read(uint8_t id, void* dst) {/*{{{*/
  // We must write a short message to trigger the servos to send data back
  const uint8_t reg = id + 0x30;
  uint8_t write_buf[2] = { reg, 0 };

  // trigger the I2C device to send data
  if (this->write(write_buf, 2) != 2) {
    return -1;
  }
  sleep_ms(3); // Give it a moment to let data come in

  // point the I2C bus at the particular register we want to read from
  if (this->write((void*)&reg, 1) != 1) {
    std::cerr << "Unable to write register pointer to I2C bus" << std::endl;
    return -1;
  }

  // Read in the data from the i2c bus
  uint8_t read_buf[2];
  int bytes_read = ::read(i2c_fd, read_buf, 2);
  if (bytes_read != 2) {
    std::cerr << "Unable to read 2 bytes from I2C bus" << std::endl;
    return bytes_read;
  }

  // Take the data we just got and convert it into a uint16_t pos and return it
  const uint16_t pos = static_cast<uint16_t>((read_buf[0] << 8) | read_buf[1]);
  memcpy(dst, (void*)&pos, 2);
  return bytes_read;
}/*}}}*/

void I2CDriver::submit_message(const I2CMessage& msg) {/*{{{*/
  std::lock_guard queue_lock(this->queue_mutex);
  this->msg_queue.push(msg);
}/*}}}*/

void I2CDriver::write_loop() {/*{{{*/
  // concept:
  // 1. Take control of the queue mutex and get the most recent message in here
  // 2. If the queue is empty, then we skip this iteration of the loop and continue (this will be the most likely path)
  // 3. If the queue is not empty, then we pop the most recent message
  // 4. Assemble a buffer for the most recent message
  // 5. Acquire the bus mutex and write the message to the mutex
  // 6. Check that we actually wrote 5 bytes to the I2C bus
  while(!(this->interrupted)) {
    I2CMessage current_msg{};
    bool has_message = false;
    {
      // Acquire the queue and get its most recent message
      std::lock_guard queue_lock(this->queue_mutex);
      if (!(this->msg_queue.empty())) {
        current_msg = this->msg_queue.front();
        this->msg_queue.pop();
        has_message = true;
      }
    }

    if (!has_message) {
      sleep_ms(100);
      continue;
    }

    // assemble the buffer
    uint16_t pos = angle_to_pos(to_servo_frame(current_msg.servo_id, current_msg.target_angle));
    uint16_t move_ms = current_msg.motion_time_ms;
    uint8_t reg = 0x10 + current_msg.servo_id;

    uint8_t write_buf[5] = {
      reg,
      static_cast<uint8_t>((pos>>8) & 0xFF),
      static_cast<uint8_t>(pos & 0xFF),
      static_cast<uint8_t>((move_ms >> 8) & 0xFF),
      static_cast<uint8_t>(move_ms & 0xFF)
    };

    // Acquire the bus mutex and write
    int bytes_written = 0;
    {
      std::lock_guard bus_lock(this->i2c_bus_mutex);
      bytes_written = this->write(write_buf, sizeof(write_buf));  
    }
    
    if (bytes_written != sizeof(write_buf)) {
      std::cerr << "Unable to write " << sizeof(write_buf) << " bytes to I2C" << std::endl;
    }
    sleep_ms(100);
  }
}/*}}}*/

Position I2CDriver::get_current_position() {/*{{{*/
  std::lock_guard position_guard(current_position_mutex);
  return current_position;
}/*}}}*/

void I2CDriver::read_loop() {/*{{{*/
  // concept:
  // 1. take control of the bus (guarded by i2c_bus_mutex)
  // 2. read the angle of all 6 servos
  // 3. release the bus 
  // 4. take control of the current_position (guarded by current_position_mutex)
  // 5. copy all 6 ANGLES (not poses) into current_position
  // 6. release current_position_mutex

  // array of newly-collected angles
  // initialize this to the current angle values
  // if one servo cannot be read from for whatever reason, skip it and maintain the previous value
  double angles[6];
  void* data = malloc(2); // don't ask me why i used malloc here
  static_assert(sizeof(Position) == sizeof(double[6]), "Error: Position struct has padding.");
  while(!(this->interrupted)) {
    {
      std::lock_guard position_guard(current_position_mutex);
      memcpy(angles, &current_position, sizeof(Position));
    }

    // acquire the bus and read from each servo id
    {
      std::lock_guard bus_lock(i2c_bus_mutex);

      int bytes_read = 0;

      for(int servo_id = 1; servo_id < 7; servo_id++) {
        bytes_read = this->read(servo_id, data);
        if (bytes_read != 2) {
          std::cerr << "Unable to read from Servo " << servo_id << "." << std::endl; 
        }
        else {
          angles[servo_id - 1] = to_servo_frame(servo_id, pos_to_angle(*(int16_t*)(data)));
        }
      }

    }

    // acquire the position and update the most recent data
    {
      std::lock_guard position_guard(current_position_mutex);
      memcpy(&current_position, angles, sizeof(Position));
    }
    sleep_ms(100);
  }
  free(data);
}/*}}}*/

void I2CDriver::set_interrupted() {/*{{{*/
  this->interrupted = true;
}/*}}}*/
