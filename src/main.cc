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

  return 0;
}
