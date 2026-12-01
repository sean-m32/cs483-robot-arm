# Project Structure

```text
cs483-robot-arm
├──bin - output binaries
│  └──release - output binaries for release build
│  └──debug - output binaries for debug build
├──docs - documentation
├──include - C++ header files
│  └──arm - files for the robot arm and arm segments
│  └──movement - files useful for motion
├──ros - all ROS files for both the Orbbec node and the CSD node
├──scripts - helper scripts for development and services
│  └──net.sh - connect to TAMU_WiFi and print IP address to ~/ip_a.txt
│  └──start_pi_services.sh - start ROS web services and website
├──services - systemd service files for running project components
│  └──arm_api.service - service file for ARM API
│  └──ros_launch_cam.service - service file for launching manufacturer ROS node
│  └──ros_launch_depth.service - service file for launching color/shape detector ROS node
│  └──ros_web.service - service file for launching website and website services
├──src - C++ source files
│  └──arm - files for the robot arm and arm segments
│  └──movement - files useful for motion
│  └──tests - old files that were only used as tests and are not compiled
├──web - all files for web UI
├──Doxyfile - file specifying Doxygen documentation generation
├──LICENSE - software license details
├──Makefile - rules for compiling code
└──README.md - starting point for documentation
```
