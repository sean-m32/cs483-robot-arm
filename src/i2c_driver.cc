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

I2CDriver::I2CDriver()/*{{{*/
      : current_position({0.0, 0.0, 0.0, 0.0, 0.0, 0.0}) {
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

  // TODO: initialize threads
}/*}}}*/

I2CDriver::~I2CDriver() {/*{{{*/
  close(i2c_fd);
}/*}}}*/

int I2CDriver::write(void* src, int bytes) {/*{{{*/
  int bytes_written = ::write(i2c_fd, src, bytes);
  if (bytes_written != bytes) {
    std::cerr << "Failed to write to the I2C bus." << std::endl;
  }
  return bytes_written;
}/*}}}*/

int I2CDriver::read(uint8_t id, void* dst) {/*{{{*/
  const uint8_t reg = id + 0x30;
  uint8_t write_buf[2] = { reg, 0 };

  // trigger the I2C device to send data
  if (this->write(write_buf, 2) != 2) {
    std::cerr << "Unable to write two bytes to I2C bus" << std::endl;
    return -1;
  }
  sleep_ms(3);

  // point the I2C bus at the particular register
  if (this->write((void*)&reg, 1) != 1) {
    std::cerr << "Unable to write register to I2C bus" << std::endl;
    return -1;
  }

  uint8_t read_buf[2];
  int bytes_read = ::read(i2c_fd, read_buf, 2);
  if (bytes_read != 2) {
    std::cerr << "Unable to read 2 bytes from I2C bus" << std::endl;
    return bytes_read;
  }

  const uint16_t pos = static_cast<uint16_t>((read_buf[0] << 8) | read_buf[1]);
  memcpy(dst, (void*)&pos, 2);
  return bytes_read;
}/*}}}*/

void I2CDriver::submission_loop() {

}

void I2CDriver::read_loop() {
  // concept:
  // 1. take control of the bus (guarded by i2c_bus_mutex)
  // 2. read the angle of all 6 servos
  // 3. release i2c_bus_mutex
  // 4. take control of the current_position (guarded by current_position_mutex)
  // 5. copy all 6 angles into current_position
  // 6. release current_position_mutex

  // array of newly-collected angles
  // initialize this to the current angle values
  // if one servo cannot be read from for whatever reason, skip it and maintain the previous value
  double angles[6];
  void* data = malloc(2);
  static_assert(sizeof(Position) == sizeof(double[6]), "Error: Position struct has padding.");
  while(true) {
    {
      std::lock_guard position_guard(current_position_mutex);
      memcpy(angles, &current_position, sizeof(Position));
    }

    // begin read transaction
    {
      std::lock_guard bus_lock_guard(i2c_bus_mutex);

      int bytes_read = 0;

      for(int servo_id = 1; servo_id < 7; servo_id++) {
        bytes_read = this->read(servo_id, data);
        if (bytes_read != 2) {
          std::cerr << "Unable to read from Servo " << servo_id << "." << std::endl; 
        }
        else {
          angles[servo_id - 1] = pos_to_angle(*(int16_t*)(data));
        }
      }

    }

    {
      std::lock_guard position_guard(current_position_mutex);
      memcpy(&current_position, angles, sizeof(Position));
    }
  }
  free(data);
}
