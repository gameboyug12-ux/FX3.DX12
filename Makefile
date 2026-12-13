# GNU Make front-end for the CMake build.
# Usage: make configure [GENERATOR="Visual Studio 17 2022"] [BUILD_DIR=build]
#        make build | make clean | make test
BUILD_DIR ?= build
GENERATOR ?=
CONFIG ?= Release
CMAKE ?= cmake
CMAKE_ARGS ?= -DXWE_BUILD_VULKAN_BACKEND=ON -DXWE_BUILD_WEBGPU_BACKEND=ON

.PHONY: all configure build clean test help
all: build

configure:
	$(CMAKE) -S . -B "$(BUILD_DIR)" $(if $(GENERATOR),-G "$(GENERATOR)",) $(CMAKE_ARGS)

build: configure
	$(CMAKE) --build "$(BUILD_DIR)" --config "$(CONFIG)" --parallel

test: build
	ctest --test-dir "$(BUILD_DIR)" -C "$(CONFIG)" --output-on-failure

clean:
	$(CMAKE) -E rm -rf "$(BUILD_DIR)"

help:
	@echo "Targets: configure build test clean"
	@echo "Options: BUILD_DIR=build CONFIG=Release GENERATOR='...'"

# SDK-specific targets (xwe-sdk-configure/build/install/test/clean).
include make/XWeEngineSDK.mk
