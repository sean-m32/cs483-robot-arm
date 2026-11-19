CXX = g++
CXX_FLAGS = -Wall -Werror -Wextra -std=c++23 -MMD -MP -pipe -O3
CXX_SUPPRESS_WARNING_FLAGS = -Wno-deprecated-enum-enum-conversion -Wno-unused-variable -Wno-unused-parameter
CXX_FLAGS += $(CXX_SUPPRESS_WARNING_FLAGS)
MAKEFLAGS += -j2
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

INCLUDE_PATH:=/usr/include/opencv4 include ros/color_shape_detector/include
INCLUDE_FLAGS := $(INCLUDE_PATH:%=-I%)

SRCS := $(shell find src -type d -name "tests" -prune -o -type f -name "*.cc" -print)
BUILD ?= release
ifeq ($(BUILD),debug)
CXX_FLAGS += -g
endif

OBJS := $(patsubst src/%.cc, bin/$(BUILD)/%.o, $(SRCS))
-include $(OBJS:.o=.d)

BRIDGE_LIB = ros/install/color_shape_detector/lib/

LIB_DEPS := arm_bridge
LIB_FLAGS = -L/usr/lib/aarch64-linux-gnu -L$(BRIDGE_LIB) -Wl,-rpath,$(abspath $(BRIDGE_LIB))
LIB_FLAGS += $(LIB_DEPS:%=-l%)

EXEC = bin/$(BUILD)/arm_test

all: $(EXEC)
	@ln -sf $(BUILD)/arm_test bin/arm_test

debug:
	@$(MAKE) BUILD=debug

$(EXEC): $(OBJS)
	$(CXX) $^ $(LIB_FLAGS) -o $@

bin/$(BUILD)/%.o: src/%.cc
	@mkdir -p $(dir $@)
	$(CXX) -c $(CXX_FLAGS) $(INCLUDE_FLAGS) $< -o $@

.PHONY: all debug clean ros

ros:
	@cd ros && MAKEFLAGS="-j2" colcon build --symlink-install --parallel-workers 1

clean:
	@echo Cleaning repository...
	@echo "  Removing bin"
	-@rm -rf bin/*
	@echo "  Removing docs"
	-@rm -rf html/ latex/
