#include <iostream>
#include <signal.h>
#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

int count = 0;

void sigalrm_handler(int signum) {
  std::cout << signum << "caught\n";
  std::cout << count << " frames captured" << std::endl;
  exit(0);
}

void img_test() {
  signal(SIGALRM, sigalrm_handler);
  cv::VideoCapture cap(0);

  if (!cap.isOpened()) {
    std::cerr << "Failed to open capture" << std::endl;
    return 1;
  }

  cv::Mat frame;

  alarm(1);
  while(true) {
    cap >> frame;
    if (frame.empty()) {
      std::cerr << "Error: blank frame" << std::endl;
      return 2;
    }
    count++;
  }
}
