# Reusable GNU Make helper for the XWe static Engine SDK.
# Include from a project Makefile: include sdk/cmake/XWeEngineSDK.mk
XWE_SDK_BUILD_DIR ?= sdk/build
XWE_SDK_CONFIG ?= Release
XWE_SDK_GENERATOR ?=
XWE_SDK_CMAKE ?= cmake
XWE_SDK_STATIC_ARGS ?= -DXWE_BUILD_STATIC_ENGINE=ON -DXWE_SDK_INSTALL=ON
XWE_SDK_FEATURE_ARGS ?= -DXWE_ENABLE_LUA54=ON

.PHONY: xwe-sdk-configure xwe-sdk-build xwe-sdk-install xwe-sdk-test xwe-sdk-clean
xwe-sdk-configure:
	$(XWE_SDK_CMAKE) -S . -B "$(XWE_SDK_BUILD_DIR)" $(if $(XWE_SDK_GENERATOR),-G "$(XWE_SDK_GENERATOR)",) $(XWE_SDK_STATIC_ARGS) $(XWE_SDK_FEATURE_ARGS)

xwe-sdk-build: xwe-sdk-configure
	$(XWE_SDK_CMAKE) --build "$(XWE_SDK_BUILD_DIR)" --config "$(XWE_SDK_CONFIG)" --target xwe_engine_sdk --parallel

xwe-sdk-install: xwe-sdk-build
	$(XWE_SDK_CMAKE) --install "$(XWE_SDK_BUILD_DIR)" --config "$(XWE_SDK_CONFIG)" --prefix "$(XWE_SDK_BUILD_DIR)/package"

xwe-sdk-test: xwe-sdk-build
	ctest --test-dir "$(XWE_SDK_BUILD_DIR)" -C "$(XWE_SDK_CONFIG)" --output-on-failure

xwe-sdk-clean:
	$(XWE_SDK_CMAKE) -E rm -rf "$(XWE_SDK_BUILD_DIR)"
