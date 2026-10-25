CXX=g++
CXX_FLAGS = -Wall -Werror -Wextra -std=c++23 -g -fPIC
CXX_SUPPRESS_WARNING_FLAGS = -Wno-deprecated-enum-enum-conversion -Wno-unused-variable -Wno-unused-parameter
CXX_FLAGS += $(CXX_SUPPRESS_WARNING_FLAGS)
MAKEFLAGS += -j$(shell nproc)

INCLUDE_PATH:=/usr/include/opencv4 include
INCLUDE_FLAGS := $(INCLUDE_PATH:%=-I%)

SRCS := $(shell find src -type d -name "tests" -prune -o -type f -name "*.cc" -print)
OBJS := $(patsubst src/%.cc, bin/%.o, $(SRCS))
LIB_SRCS := $(shell find src -type d -name "tests" -prune -o -type f -name "*.cc" ! -path "src/main.cc" -print)
LIB_OBJS := $(patsubst src/%.cc, bin/%.o, $(SRCS))

LIB_DEPS := opencv_core opencv_videoio opencv_highgui opencv_imgcodecs opencv_imgproc
LIB_FLAGS = -L/usr/lib/aarch64-linux-gnu
LIB_FLAGS += $(LIB_DEPS:%=-l%)

EXEC=bin/arm_test
OUT_LIB=bin/libpiarm.so

all: $(OUT_LIB) $(EXEC)
lib: $(OUT_LIB)

$(OUT_LIB): $(LIB_OBJS)
	$(CXX) -shared $^ -o $@

$(EXEC): $(OBJS)
	$(CXX) $^ $(LIB_FLAGS) -o $@

bin/%.o: src/%.cc
	@mkdir -p $(dir $@)
	$(CXX) -c $(CXX_FLAGS) $(INCLUDE_FLAGS) $< -o $@

bin/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) -c $(CXX_FLAGS) $(INCLUDE_FLAGS) $< -o $@

.PHONY: clean

clean:
	@echo Cleaning repository...
	@echo "  Removing bin"
	-@rm -rf bin/*
	@echo "  Removing docs"
	-@rm -rf html/ latex/




# STATE MACHINE RULES
# State machine runner
STATE_MACHINE_SRCS := src/tests/state_machine.cc src/control/Actions.cc src/control/Arm_State_Machine.cc src/arm/Robot_Arm.cc src/arm/Arm_Segment.cc src/i2c_driver.cc src/util.cc src/movement/movement_util.cc

# Scan tests. Needs OpenCV and pkg-config.
OPENCV_FLAGS = $(shell pkg-config --cflags --libs opencv4)
VISION_SRCS := src/vision/camera.cpp src/vision/scanner.cpp src/vision/object_finder.cpp src/vision/color_analyzer.cpp src/vision/shape_analyzer.cpp
OBJS += $(patsubst src/%.cpp, bin/%.o, $(VISION_SRCS))
SCAN_SRCS := src/control/actions.cc src/util.cc $(VISION_SRCS)
ARM_TEST_SRCS := src/arm/robot_arm.cc src/arm/arm_segment.cc src/i2c_driver.cc src/movement/movement_util.cc
SCAN_TEST_SRCS := src/tests/scan.cc $(SCAN_SRCS) $(ARM_TEST_SRCS)
STATE_MACHINE_SRCS := src/tests/state_machine.cc src/control/arm_state_machine.cc $(SCAN_SRCS) $(ARM_TEST_SRCS)

.PHONY: run-state-machine state-machine scan-vision scan
state-machine: bin/state_machine
scan-vision: bin/scan_vision
scan: bin/scan

bin/scan_vision: src/tests/scan_vision.cc $(VISION_SRCS) $(shell find include -type f)
	@mkdir -p $(dir $@)
	$(CXX) $(CXX_FLAGS) -Iinclude src/tests/scan_vision.cc $(VISION_SRCS) $(OPENCV_FLAGS) -pthread -o $@

bin/scan: $(SCAN_TEST_SRCS) $(shell find include -type f)
	@mkdir -p $(dir $@)
	$(CXX) $(CXX_FLAGS) -Iinclude $(SCAN_TEST_SRCS) $(OPENCV_FLAGS) -pthread -o $@

run-state-machine: bin/state_machine
	./bin/state_machine

bin/state_machine: $(STATE_MACHINE_SRCS) $(shell find include -type f)
	@mkdir -p $(dir $@)
	$(CXX) $(CXX_FLAGS) -Iinclude $(STATE_MACHINE_SRCS) -pthread -o $@
