#include <iostream>
#include <stdlib.h>
#include <cstring>
#include <csignal>
#include "i2c_driver.hh"
#include "util.hh"

I2CDriver driver;
bool sigint_caught = false;

void handle_sigint(int sig) {
  sigint_caught = true;
  std::cout << "Signal " << strsignal(sig) << " caught. Exiting..." << std::endl;
  driver.set_interrupted(); 
}

int main() {
  signal(SIGINT, handle_sigint);
  // Servo Write Test
  // for(uint8_t i = 1; i < 7; i++) {
  //   for(double angle = 60; angle < 120; angle += 20) {
  //     if (i >= 2 || i <= 4) {
  //       angle = 180.0 - angle;
  //     }

  //     uint16_t pos = angle_to_pos(angle);
  //     uint16_t move_ms = 500;
  //     uint8_t reg = 0x10 + i;
  //     uint8_t write_buffer[5] = {
  //       reg,
  //       static_cast<uint8_t>((pos >> 8) & 0xFF),
  //       static_cast<uint8_t>(pos & 0xFF),
  //       static_cast<uint8_t>((move_ms >> 8) & 0xFF),
  //       static_cast<uint8_t>(move_ms & 0xFF)
  //     };

  //     int bytes_written = driver.write(write_buffer, sizeof(write_buffer));
  //     printf("Moving servo %d to angle %f\n", i, angle);
  //     if (bytes_written != sizeof(write_buffer)) {
  //       printf("\tUnable to write all %ld bytes to I2C\n", sizeof(write_buffer));
  //     }
  //     else {
  //       printf("\t%d bytes written\n", bytes_written);
  //     }
  //     sleep_ms(3000);

  //     int bytes_read = driver.read(i, src);
  //     if (bytes_read != 2) {
  //       return -1;
  //     }
  //     int16_t data = *(int16_t*)(src);
  //     printf("    Data reading from servo %d: %f\n", i, pos_to_angle(data));

  //   }
  // }
  // End Servo Write Test
  
  // uint8_t servo_id = 3;
  // double angle = 45.0;
  // uint16_t pos = angle_to_pos(angle);
  // uint16_t move_ms = 500;
  // uint8_t reg = 0x10 + servo_id;
  // uint8_t write_buffer[5] = {
  //   reg,
  //   static_cast<uint8_t>((pos >> 8) & 0xFF),
  //   static_cast<uint8_t>(pos & 0xFF),
  //   static_cast<uint8_t>((move_ms >> 8) & 0xFF),
  //   static_cast<uint8_t>(move_ms & 0xFF)
  // };

  // int bytes_written = driver.write(write_buffer, sizeof(write_buffer));
  // printf("Moving servo %d to angle %f\n", servo_id, angle); 
  // printf("  Wrote %d bytes to I2C bus.\n", bytes_written);

  // reg += 1;
  // write_buffer[0] = reg;
  // sleep_ms(200);
  // bytes_written = driver.write(write_buffer, sizeof(write_buffer));
  // printf("\nMoving servo %d to angle %f\n", servo_id, angle);
  // printf("  Wrote %d bytes to I2C bus.\n", bytes_written);
  
  // New I2C Driver Test
  sleep(2);
  Position curr = driver.get_current_position();
  std::cout << "Current position: " << curr.angle_1 << ", " << curr.angle_2 << std::endl;

  // I2CMessage move_base_servo = {1, 90.0, 500.0};
  // I2CMessage move_shoulder_servo = {2, 90.0, 500.0};
  // I2CMessage move_elbow_servo = {3, 90.0, 500.0};
  // I2CMessage move_wrist_servo = {4, 90.0, 500.0};
  // I2CMessage move_twist_servo = {5, 90.0, 500.0};
  // I2CMessage move_claw_servo = {6, 90.0, 500.0};
  // driver.submit_message(&move_base_servo);
  // driver.submit_message(&move_shoulder_servo);
  // driver.submit_message(&move_elbow_servo);
  // driver.submit_message(&move_wrist_servo);
  // driver.submit_message(&move_twist_servo);
  // driver.submit_message(&move_claw_servo);
  // while(true) {
  //   sleep(1);
  //   if (sigint_caught) break;
  // }

  double base_angle = 0.0;
  I2CMessage move_base_servo = {1, base_angle, 1000.0};

  while(!sigint_caught) {
    driver.submit_message(&move_base_servo);
    
    if (base_angle < 270.0) base_angle += 30.0;
    else base_angle -= 30.0;
    move_base_servo.target_angle = base_angle;
    sleep(2);
  }
  return 0;
}
