# Makefile

`make` is the main utility required for compiling the project. There are a variety of different variables and rules, and it is a rather large Makefile, so this page will attempt to explain it.

# Basic Idea

Find all source files in the `src` folder that have a file extension of `.cc` (that are not located in `src/tests`). Compile and assemble each one into a `.o` file, and then link everything together.

# Usage

To compile our ROS node (in the `ros` folder), run `make ros` (this will invoke CMake, which is the build system that ROS uses). To compile all of our plain C++ code (non-ROS) code, simply run `make`.

NOTE: If you are compiling for the first time, you **must** run `make ros` before you run `make`.

Running `make` actually outputs two executables. One, `bin/api`, is an executable that runs the arm API to be used with the website. If you want to use the website, you must be running the `arm_api` service (see [Development](Development.md)). The other, `bin/arm_test`, is an executable that runs whatever test functions you would like. More specifically: you may specify two files in the `src` folder that have a `main()` function. One, the API, must be in `src/api.cc`. The other can be called whatever you like, but it must be in `src` and it must end in `.cc`. This `main()` function is what will be executed by `bin/arm_test`.

# Release vs. Debug Builds

We have two different types of builds: release builds, and debug builds. Release builds have maximum compiler optimizations enabled, and debug builds have zero compiler optimizations and include debug flags.

Additionally, when switching between release and debug builds (e.g. running `make` vs `make debug`), the compilations are kept between runs, and the files `bin/api` and `bin/arm_test` are symlinks that are swapped to the latest release. Practically, this means that if you run `make`, then `bin/api` and `bin/arm_test` will be "release" versions; then if you run `make debug`, then `bin/api` and `bin/arm_test` will then become "debug" versions, but you can still access the original release executables at `bin/release/api` and `bin/release/arm_test`.

# Makefile Rules (In Detail)
- `all` - compile everything to make the executables `EXEC` and `API` (does not compile ROS nodes)
- `api` - only compiles the API executable
- `debug` - same as `all`, but compiles with debug flags and compiler optimizations disabled
- `ros` - compile the color shape detector using `colcon`
- `clean` - clean up the repository (remove binaries and HTML/LaTeX generated documentation)
- `docs` - for compiling the documentation

# Variables (In Detail)

Fair warning that this section will be rather verbose. Most do not need to read this section, unless you are editing the Makefile (in which case be careful about what you are doing).

- `CXX` - the compiler, `g++`
- `CXX_FLAGS` - general compiler flags
- `CXX_SUPPRESS_WARNING_FLAGS` - compiler flags used to suppress only specific types of warnings (mainly for suppressing warnings from OpenCV libraries)
- `MAKEFLAGS` - general flags for the Makefile (only used to set the core count)
- `.DEFAULT_GOAL` - when `make` is run with no specific rules, just run the `all` rule
- `.DELETE_ON_ERROR` - when `make` errors out (e.g. a file fails to compile), delete the object files generated

- `INCLUDE_PATH` - path to all include directories relative to the Makefile
- `INCLUDE_FLAGS` - flags for the compiler to locate the include directories, using `INCLUDE_PATH`

- `SRCS` - list of all `.cc` files in the `src` folder, excluding the `tests` folder.

- `MAIN_RE` - regex used to identify which non-`api.cc` file has `main()` in it
- `OTHER_MAIN_FILE` - file name of other file containing `main()`
- `COMMON_SRCS` - source files that are shared between `api` and `arm_test`
- `API_SRCS` - complete list of all sources required to build `api`
- `OTHER_SRCS` - complete list of all sources required to build `arm_test`

- `BUILD` - if we are compiling a "release" or "debug" version (debug version has debug flags enabled and compiler optimizations disabled)

- `API_OBJS` - list of all `.o` files corresponding to `API_SRCS`
- `OTHER_OBJS` - list of all `.o` files corresponding to `OTHER_SRCS`

- `BRIDGE_LIB` - path to dynamically linked library for main file launching ROS node

- `LIB_DEPS` - libraries we need to link in
- `LIB_FLAGS` - flags for linking libraries properly

- `EXEC` - final output executable for `arm_test`
- `API` - final output executable for the API
