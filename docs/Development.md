# Development Approach

The code is going to live on the RasPi. We use GitHub for version control and collaboration, but for the most part development is done directly on the RasPi. This will be done over SSH, either in a terminal or in a VS Code session (you can read documentation for SSH and VSCode SSH). If you are unfamiliar with SSH, what it boils down to is it's a way to remotely log into another computer over a terminal. So you will be writing code on the RasPi, but you won't have a direct keyboard and mouse connection -- you'll be connecting to it from your own computer.

# VS Code

To connect to the RasPi over SSH within VS Code, read the documentation here: https://code.visualstudio.com/docs/remote/ssh

If you don't want to use VS Code and you prefer to use a terminal text editor, you probably already know what you're doing. If not, start off with using `nano`.

# Running systemd Services

To keep things running in the background, we use systemd services (which is basically just a background task that's always running). We have 4 systemd services: `ros_launch_cam`, `ros_launch_depth`, `arm_api`, and `ros_web`.
- `ros_launch_cam`: Launches the Orbbec SDK Camera node
- `ros_launch_depth`: Launches the color/shape detector node
- `ros_web`: Runs all of the web services in ROS needed for the website, and starts running the website
- `arm_api`: Runs the API executable for the arm

Each of these services need to be started upon powerup of the RasPi. To do this, run `sudo systemctl start ros_launch_cam ros_launch_depth ros_web arm_api`.

If you are actively developing and need to recompile/restart the associated service, e.g.:
- If you are developing the color/shape detector node, once you recompile it with `make ros` run `sudo systemctl restart ros_launch_depth`
- If you are developing the website, run `sudo systemctl restart ros_web` (this will automatically rebuild the website if necessary)
- If you are developing the API, once you recompile it with `make` run `sudo systemctl restart arm_api`

# Compilation

- To compile everything for the arm API and/or text executables, run `make` from the project root
- To compile all of the ROS code, run `make ros` from the project root
- To compile the website, restart the `ros_web` service

For more detailed compilation information, see [Makefile](Makefile.md)
