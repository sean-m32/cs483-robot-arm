# Makefile

`make` is the main utility required for compiling the project. There are a variety of different variables and rules, and it is a rather large Makefile, so this document will attempt to explain it.

# Overall Idea

Find all source files in the `src` folder that have a file extension of `.cc`. Compile and assemble each one into a `.o` file, and then link everything together.

# Usage

To compile all of our plain C++ code (non-ROS) code, simply run `make`. To compile our ROS node (in the `ros` folder), run `make ros` (this will invoke CMake, which is the build system that ROS uses).

# Variables (In Detail)

Just a fair warning that this section will be rather verbose.
- `CXX` - the compiler, `g++`
- `CXX_FLAGS` - general compiler flags
- `CXX_SUPPRESS_WARNING_FLAGS` - compiler flags used to suppress only specific types of warnings (mainly for suppressing warnings from OpenCV libraries)
- `MAKEFLAGS` - general flags for the Makefile (only used to set the core count)
- `.DEFAULT_GOAL` - when `make` is run with no specific rules, just run the `all` rule
- `.DELETE_ON_ERROR` - when `make` errors out (e.g. a file fails to compile), delete the object files

- `INCLUDE_PATH` - path to all include directories relative to the Makefile
- `INCLUDE_FLAGS` - flags for the compiler to locate the include directories, using `INCLUDE_PATH`

- `SRCS` - list of all `.cc` files in the `src` folder
- `BUILD` - if we are compiling a "release" or "debug" version (debug version has debug flags enabled)
- `OBJS` - list of all `.o` files corresponding to the list of `.cc` files

- `BRIDGE_LIB` - dynamically linked library for main file launching ROS node
- `LIB_DEPS` - libraries we need to link in
- `LIB_FLAGS` - flags for linking libraries properly

- `EXEC` - final output executable

# Rules (In Detail)
- `all` - compile everything to make the final executable `EXEC` (does not compile ROS nodes)
- `debug` - same as `all`, but compiles with debug flags
- `ros` - compile the color shape detector with `colcon build`
- `clean` - clean up the repository (remove all binaries and all generated documentation)
