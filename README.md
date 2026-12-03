# CSCE 483 Capstone Project: 6-DOF Robot Arm

Authors: Sean Mahon, Jade Azahar, John Matamoros, David Cheung, Mauricio Aguilar Alonso

# Overview

This is a (mostly) self-contained repository with a custom software stack for a Yahboom Dofbot-Ultra six-degree-of-freedom robot arm. The arm is controlled by a Raspberry Pi running the code in this repository. There are multiple components of this project, all contained in this repository:

1. There is a ROS node (`orbbec_camera`), provided by the arm camera's manufacturer (in this repo, it can be found at `ros/cam_node`. It is a submodule pointing to the manufacturer's repo).
2. There is a ROS node (`color_shape_detector_node`), in this repository (can be found at `ros/color_shape_detector`).
3. There is a website, which serves as a GUI to control the arm with (in this repo, it can be found in `web`).
4. There is a C++ executable, which serves as the API that the website connects to.

# Dependencies

For a guide in installing dependencies, see [docs/Setup.md]
- `ros-jazzy-desktop` (for all ROS nodes)
- `build-essential` (compilers, make, etc.)
- `cmake` (for compiling ROS nodes)
- `git` (for version control)
- `npm` (for the website)
- `CrowCpp` (for the C++ API)
- `doxygen` (for generating documentation)
