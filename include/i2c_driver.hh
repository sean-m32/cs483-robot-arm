#pragma once

#include <iostream>
#include <cstdint>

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
  int write(void* src, int bytes);
  int read(uint8_t id, void* dst);

 private:
  int i2c_fd;
};
