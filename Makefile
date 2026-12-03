CXX = g++
CXX_FLAGS = -Wall -Werror -Wextra -std=c++23 -MMD -MP -pipe -DASIO_SEPARATE_COMPILATION
CXX_SUPPRESS_WARNING_FLAGS = -Wno-deprecated-enum-enum-conversion -Wno-unused-variable -Wno-unused-parameter
CXX_FLAGS += $(CXX_SUPPRESS_WARNING_FLAGS)
MAKEFLAGS += -j2 --output-sync=target
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

INCLUDE_PATH:=/usr/include/opencv4 include ros/color_shape_detector/include
INCLUDE_FLAGS := $(INCLUDE_PATH:%=-I%)

SRCS := $(shell find src -type d -name "tests" -prune -o -type f -name "*.cc" ! -name "asio.cc" -print)

MAIN_RE := ^[[:space:]]*int[[:space:]]+main[[:space:]]*\(
OTHER_MAIN_FILE := $(shell grep -lE '$(MAIN_RE)' /dev/null $(filter-out src/api.cc,$(SRCS)))
COMMON_SRCS := $(filter-out src/api.cc $(OTHER_MAIN_FILE),$(SRCS))
API_SRCS := $(COMMON_SRCS) src/api.cc src/asio.cc
OTHER_SRCS := $(COMMON_SRCS) $(OTHER_MAIN_FILE)

BUILD ?= release
ifeq ($(BUILD),debug)
CXX_FLAGS += -g
else
CXX_FLAGS += -O3
endif

API_OBJS := $(patsubst src/%.cc, bin/$(BUILD)/%.o, $(API_SRCS))
OTHER_OBJS := $(patsubst src/%.cc, bin/$(BUILD)/%.o, $(OTHER_SRCS))
-include $(sort $(API_OBJS:.o=.d) $(OTHER_OBJS:.o=.d))

BRIDGE_LIB = ros/install/color_shape_detector/lib/

LIB_DEPS := arm_bridge
LIB_FLAGS = -L/usr/lib/aarch64-linux-gnu -L$(BRIDGE_LIB) -Wl,-rpath,$(abspath $(BRIDGE_LIB))
LIB_FLAGS += $(LIB_DEPS:%=-l%)

EXEC = bin/$(BUILD)/arm_test
API = bin/$(BUILD)/api

OK_STRING := \033[38;5;40m [OK] \033[0m

all: $(EXEC) $(API)
	@ln -sf $(BUILD)/arm_test bin/arm_test
	@ln -sf $(BUILD)/api bin/api

debug:
	@$(MAKE) BUILD=debug

api: $(API)
	@ln -sf $(BUILD)/api bin/api

$(EXEC).objs: FORCE
	$(if $(filter-out 1,$(words $(OTHER_MAIN_FILE))),$(error arm_test needs exactly one main() outside src/api.cc, found: '$(OTHER_MAIN_FILE)'))
	@mkdir -p $(dir $@)
	@echo '$(OTHER_OBJS)' | cmp -s - $@ || echo '$(OTHER_OBJS)' > $@

$(EXEC): $(OTHER_OBJS) $(EXEC).objs
	@echo -n "Linking for main test executable"
	@$(CXX) $(filter %.o,$^) $(LIB_FLAGS) -o $@
	@printf "$(OK_STRING)\n"

$(API): $(API_OBJS)
	@echo -n "Linking for api executable"
	@$(CXX) $^ $(LIB_FLAGS) -o $@
	@printf "$(OK_STRING)\n"

bin/$(BUILD)/%.o: src/%.cc
	@mkdir -p $(dir $@)
	@echo -n "Compiling $<"
	@$(CXX) -c $(CXX_FLAGS) $(INCLUDE_FLAGS) $< -o $@
	@printf "$(OK_STRING)\n"

docs:
	@echo -n "Compiling documentation"
	@doxygen > /dev/null 2>&1
	@printf "$(OK_STRING)\n"

.PHONY: all debug clean ros api FORCE docs
FORCE:

ros:
	@cd ros && MAKEFLAGS="-j2" colcon build --symlink-install --parallel-workers 1 --cmake-args -DCMAKE_BUILD_TYPE=Release

clean:
	@echo Cleaning repository...
	@echo "  Removing bin"
	-@rm -rf bin/*
	@echo "  Removing docs"
	-@rm -rf html/ latex/
