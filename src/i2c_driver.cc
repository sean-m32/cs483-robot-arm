#include <iostream>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <cstring>
#include <linux/i2c-dev.h>

#include "i2c_driver.hh"
#include "util.hh"

I2CDriver::I2CDriver() {/*{{{*/
  i2c_fd = open(I2C_BUS, O_RDWR);
  if (i2c_fd < 0) {
    std::cerr << "Failed to open I2C bus." << std::endl;
    exit(1);
  }

  if (ioctl(i2c_fd, I2C_SLAVE, I2C_ADDR) < 0) {
    std::cerr << "Failed to acquire bus access/communicate with slave." << std::endl;
    close(i2c_fd);
    exit(2);
  }
}/*}}}*/

I2CDriver::~I2CDriver() {
  close(i2c_fd);
}

int I2CDriver::write(void* src, int bytes) {/*{{{*/
  int bytes_written = ::write(i2c_fd, src, bytes);
  if (bytes_written != bytes) {
    std::cerr << "Failed to write to the I2C bus." << std::endl;
  }
  return bytes_written;
}/*}}}*/

int I2CDriver::read(uint8_t id, void* dst) {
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
  }

  const uint16_t pos = static_cast<uint16_t>((read_buf[0] << 8) | read_buf[1]);
  memcpy(dst, (void*)&pos, 2);
  return bytes_read;
}
