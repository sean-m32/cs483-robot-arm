# Setup Guide for CSCE 483 Robot Arm

# Hardware Prerequisites
- Raspberry Pi (4 or 5 is acceptable)
- MicroSD card with at least 32 GB storage

# Operating System Setup
- Install the [Raspberry Pi Imager](https://www.raspberrypi.com/software/) on your laptop/PC
- Insert your MicroSD card and install Ubuntu 24.04 to the MicroSD card

# Connecting to TAMU_WiFi
- To set up the WiFi connection, run `sudo nmcli conn add type wifi con-name "TAMU_WiFi" ifname "wlan0" ssid "TAMU_WiFi" wifi-sec.key-mgmt wpa-eap 802-1x.eap peap 802-1x.phase2-auth mschapv2 802-1x.identity "YOUR_NETID" 802-1x.password "YOUR_PASSWORD"`
- To connect to the WiFi, run `sudo nmcli conn up TAMU_WiFi`

# Software Installation
Once you have the RasPi powered up and connected, run:
- `sudo apt update && sudo apt upgrade` (upgrades your system's packages)
- `sudo apt install build-essential git cmake doxygen` (installs compilers, git, cmake, doxygen)

# Set up Git and Clone Repository
- Read the [GitHub documentation to generate an SSH key](https://docs.github.com/en/authentication/connecting-to-github-with-ssh/generating-a-new-ssh-key-and-adding-it-to-the-ssh-agent)
- Read the [GitHub documentation for adding an SSH key to your account](https://docs.github.com/en/authentication/connecting-to-github-with-ssh/adding-a-new-ssh-key-to-your-github-account)
- Run `mkdir /code && cd /code`
- Run `git clone git@github.com:CSCE483-Fall2026/Robotics-Project.git` (or whatever the link is to the repository)
- Run `mv Robotics-Project cs483-robot-arm` (this is important for resolving filepaths in systemd services and scripts)

# Set up systemd services

Inside the `services` folder of the repository, there are four systemd services in there, with the following purposes:
- `ros_launch_cam.service`: launches the manufacturer's ROS node for the camera
- `ros_launch_depth.service`: launches our custom ROS node for camera image processing
- `arm_api.service`: launches the arm's API
- `ros_web.service`: launches the services needed to run the website, as well as compiling and running the website with `npm`

To install the services, run the following commands:
- `cd /code/cs483-robot-arm`
- `sudo cp services/* /etc/systemd/system/`

To start the services, run the following command: `sudo systemctl start ros_launch_cam ros_launch_depth arm_api ros_web`

For more specific directions on compilation and using the systemd services, see [Development](Development.md).

# Compiling for the first time

- `cd /code/Robotics-Project`
- `make ros` (this can take up to 30 minutes, due to the size of the manufacturer ROS node)
- `make` (this shouldn't take more than 3-5 minutes, and subsequent builds should be faster)
