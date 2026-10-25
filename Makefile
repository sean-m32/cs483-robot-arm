CXX=g++
.DEFAULT_GOAL := all
CXX_FLAGS = -Wall -Werror -Wextra -std=c++23 -g -fPIC
CXX_SUPPRESS_WARNING_FLAGS = -Wno-deprecated-enum-enum-conversion -Wno-unused-variable -Wno-unused-parameter
CXX_FLAGS += $(CXX_SUPPRESS_WARNING_FLAGS)
MAKEFLAGS += -j$(shell nproc)

INCLUDE_PATH:=/usr/include/opencv4 include
# INCLUDE_PATH=include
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


all: $(EXEC)
lib: $(OUT_LIB)

$(OUT_LIB): $(LIB_OBJS)
	$(CXX) -shared $^ -o $@

$(EXEC): $(OBJS)
	$(CXX) $^ $(LIB_FLAGS) -o $@

bin/%.o: src/%.cc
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

.PHONY: state-machine
state-machine: bin/state_machine

.PHONY: run-state-machine
run-state-machine: bin/state_machine
	./bin/state_machine

bin/state_machine: $(STATE_MACHINE_SRCS) $(shell find include -type f)
	@mkdir -p $(dir $@)
	$(CXX) $(CXX_FLAGS) -Iinclude $(STATE_MACHINE_SRCS) -pthread -o $@
