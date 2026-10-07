CXX=g++
CXX_FLAGS = -Wall -Werror -Wextra -std=c++23 -g
CXX_SUPPRESS_WARNING_FLAGS = -Wno-deprecated-enum-enum-conversion -Wno-unused-variable -Wno-unused-parameter
CXX_FLAGS += $(CXX_SUPPRESS_WARNING_FLAGS)
MAKEFLAGS += -j$(shell nproc)

INCLUDE_PATH:=/usr/include/opencv4 include
# INCLUDE_PATH=include
INCLUDE_FLAGS := $(INCLUDE_PATH:%=-I%)

SRCS := $(shell find src -type d -name "tests" -prune -o -type f -name "*.cc" -print)
OBJS := $(patsubst src/%.cc, bin/%.o, $(SRCS))

LIBS := opencv_core opencv_videoio opencv_highgui opencv_imgcodecs opencv_imgproc
LIB_FLAGS = -L/usr/lib/aarch64-linux-gnu
LIB_FLAGS += $(LIBS:%=-l%)

EXEC=bin/arm_test

all: $(EXEC)

$(EXEC): $(OBJS)
	$(CXX) $^ $(LIB_FLAGS) -o $@

bin/%.o: src/%.cc
	@mkdir -p $(dir $@)
	$(CXX) -c $(CXX_FLAGS) $(INCLUDE_FLAGS) $< -o $@

.PHONY: clean

clean:
	@echo Cleaning repository...
	-@rm -rf bin/*
	-@rm $(EXEC) 2>/dev/null
