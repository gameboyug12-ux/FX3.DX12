cmake_minimum_required(VERSION 3.24)

# Bootstrap vcpkg on Windows so vcpkg.json dependencies are installed at configure time.
if(WIN32)
    option(XWE_AUTO_VCPKG "Automatically bootstrap vcpkg and install manifest dependencies" OFF)
    if(XWE_AUTO_VCPKG AND NOT CMAKE_TOOLCHAIN_FILE)
        find_program(XWE_GIT_EXECUTABLE NAMES git git.exe)
        if(NOT XWE_GIT_EXECUTABLE)
            message(FATAL_ERROR "XWE_AUTO_VCPKG is ON but Git was not found. Install Git or set -DXWE_AUTO_VCPKG=OFF and provide dependencies manually.")
        endif()
        set(_XWE_VCPKG_ROOT "${CMAKE_BINARY_DIR}/_deps/vcpkg")
        if(NOT EXISTS "${_XWE_VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
            file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/_deps")
            execute_process(
                COMMAND "${XWE_GIT_EXECUTABLE}" clone --depth 1 https://github.com/microsoft/vcpkg.git "${_XWE_VCPKG_ROOT}"
                RESULT_VARIABLE _XWE_VCPKG_CLONE_RESULT
                COMMAND_ECHO STDOUT)
            if(NOT _XWE_VCPKG_CLONE_RESULT EQUAL 0)
                message(FATAL_ERROR "Failed to clone vcpkg. Check internet access and Git.")
            endif()
        endif()
        if(NOT EXISTS "${_XWE_VCPKG_ROOT}/vcpkg.exe")
            execute_process(
                COMMAND "${_XWE_VCPKG_ROOT}/bootstrap-vcpkg.bat" -disableMetrics
                WORKING_DIRECTORY "${_XWE_VCPKG_ROOT}"
                RESULT_VARIABLE _XWE_VCPKG_BOOTSTRAP_RESULT
                COMMAND_ECHO STDOUT)
            if(NOT _XWE_VCPKG_BOOTSTRAP_RESULT EQUAL 0)
                message(FATAL_ERROR "vcpkg bootstrap failed.")
            endif()
        endif()
        set(CMAKE_TOOLCHAIN_FILE "${_XWE_VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "vcpkg toolchain" FORCE)
        set(VCPKG_MANIFEST_MODE ON CACHE BOOL "Enable vcpkg manifest mode" FORCE)
        set(VCPKG_ROOT "${_XWE_VCPKG_ROOT}" CACHE PATH "vcpkg root" FORCE)
        message(STATUS "XWe: vcpkg bootstrapped; manifest dependencies will be installed automatically.")
    endif()
endif()

project(FX3DX12 VERSION 0.5.8 DESCRIPTION "FX3.DX12 engine release 0.5.8_s" LANGUAGES CXX)

# Optional upstream Lua 5.4 full C ABI, vendored-at-configure and statically linked.
option(XWE_ENABLE_LUA54 "Build upstream Lua 5.4 sandbox runtime for mission scripts" ON)
option(XWE_BUILD_SCRIPT_TESTS "Build scripting compiler and Lua mission runtime tests" OFF)
if(XWE_ENABLE_LUA54)
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/XWeLua54.cmake)
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Only 64-bit builds are supported.")
endif()
if(WIN32)
    set(_XWE_DX12_DEFAULT ON)
else()
    set(_XWE_DX12_DEFAULT OFF)
endif()
option(XWE_BUILD_DX12_BACKEND "Build native Direct3D 12 modules (Windows only)" ${_XWE_DX12_DEFAULT})
if(XWE_BUILD_DX12_BACKEND AND NOT WIN32)
    message(FATAL_ERROR "D3D12 is Windows-only. Disable XWE_BUILD_DX12_BACKEND on Linux/macOS.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(FX3_BUILD_RENDERER "Build the legacy standalone FX3 renderer" OFF)
option(XWE_BUILD_ENGINE "Build XWe native modules" ON)
option(XWE_BUILD_STATIC_ENGINE "Build engine modules as static libraries (.lib/.a) for final-game linking" ON)
if(XWE_BUILD_STATIC_ENGINE)
    set(XWE_LIBRARY_TYPE STATIC)
    message(STATUS "XWe: static-engine mode enabled; native modules will produce .lib/.a archives")
else()
    set(XWE_LIBRARY_TYPE SHARED)
endif()
option(XWE_BUILD_CSHARP "Build the managed XWe C# API when dotnet is available" OFF)
option(XWE_BUILD_DOTNET_TARGETS "Include .NET/C# targets in the default ALL_BUILD" OFF)
option(XWE_ENABLE_DEBUG_LAYER "Enable the D3D12 debug layer in Debug builds" ON)
option(XWE_ENABLE_FSR3 "Enable optional FSR3 runtime loader support" OFF)
option(XWE_BUILD_DEFERRED_GAME_SAMPLE "Build the starter Win32 deferred-game window" OFF)
option(XWE_BUILD_GAME0 "Build the src/game/0 Win32 game executable" ON)
option(XWE_BUILD_DX12_WINDOW_DEMO "Build standalone Win32/D3D12 window and main-loop demo" ON)
if(WIN32 AND XWE_BUILD_DX12_BACKEND AND XWE_BUILD_DX12_WINDOW_DEMO)
    add_subdirectory(samples/dx12_window_demo)
    add_subdirectory(samples/dx12_pyramid_demo)
endif()

if(WIN32)
    set(FX3_COMMON_DEFINITIONS UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
else()
    set(FX3_COMMON_DEFINITIONS)
endif()

if(FX3_BUILD_RENDERER AND NOT WIN32)
    message(FATAL_ERROR "FX3_BUILD_RENDERER is the legacy Win32/DX12 renderer; use xwerender on this platform.")
endif()
if(FX3_BUILD_RENDERER)
    add_executable(FX3DX12 WIN32
        src/main.cpp src/ObjLoader.cpp src/Texture.cpp src/TEX.cpp src/Renderer.cpp)
    target_include_directories(FX3DX12 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(FX3DX12 PRIVATE ${FX3_COMMON_DEFINITIONS})
    target_compile_features(FX3DX12 PRIVATE cxx_std_20)
    target_link_libraries(FX3DX12 PRIVATE d3d12 dxgi dxguid d3dcompiler)
    if(MSVC)
        target_compile_options(FX3DX12 PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()
endif()

# Platform-neutral ABI v2 contract and thin backend facade.
add_library(xwe_ui_abi STATIC src/rendering/UIRenderABI.cpp)
target_include_directories(xwe_ui_abi PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
target_compile_features(xwe_ui_abi PUBLIC cxx_std_20)
target_compile_definitions(xwe_ui_abi PUBLIC XWE_UI_ABI_STATIC PRIVATE XWE_UI_ABI_BUILD)

add_library(xwe_rhi_abi2 STATIC src/rendering/CommonRenderABI2.cpp)
target_include_directories(xwe_rhi_abi2 PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
target_compile_features(xwe_rhi_abi2 PUBLIC cxx_std_20)
target_compile_definitions(xwe_rhi_abi2 PUBLIC XWE_RHI2_STATIC PRIVATE XWE_RHI2_BUILD)

option(XWE_BUILD_RHI2_NULL_BACKEND "Build ABI v2 null/headless provider" ON)
if(XWE_BUILD_RHI2_NULL_BACKEND)
    add_library(xwe_rhi2_null STATIC src/rendering/NullBackendABI2.cpp)
    target_include_directories(xwe_rhi2_null PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(xwe_rhi2_null PUBLIC cxx_std_20)
    target_link_libraries(xwe_rhi2_null PUBLIC xwe_rhi_abi2)
endif()

option(XWE_BUILD_RHI2_D3D12_WRAPPER "Build D3D12 ABI-v2 wrapper on Windows" OFF)
if(WIN32 AND XWE_BUILD_RHI2_D3D12_WRAPPER)
    add_library(xwe_rhi2_d3d12_wrapper STATIC src/rendering/D3D12BackendWrapper.cpp)
    target_include_directories(xwe_rhi2_d3d12_wrapper PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(xwe_rhi2_d3d12_wrapper PUBLIC cxx_std_20)
    target_link_libraries(xwe_rhi2_d3d12_wrapper PUBLIC xwe_rhi_abi2 d3d12 dxgi)
endif()

option(XWE_BUILD_RHI2_METAL_WRAPPER "Build Metal ABI-v2 wrapper on Apple platforms" OFF)
if(APPLE AND XWE_BUILD_RHI2_METAL_WRAPPER)
    enable_language(OBJCXX)
    add_library(xwe_rhi2_metal_wrapper STATIC src/rendering/MetalBackendWrapper.mm)
    target_include_directories(xwe_rhi2_metal_wrapper PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(xwe_rhi2_metal_wrapper PUBLIC cxx_std_20)
    target_link_libraries(xwe_rhi2_metal_wrapper PUBLIC xwe_rhi_abi2 "-framework Metal" "-framework QuartzCore")
endif()

if(XWE_BUILD_ENGINE)
  if(XWE_BUILD_DX12_BACKEND)
    set(DXC_EXECUTABLE "" CACHE FILEPATH "Path to DirectX Shader Compiler (dxc.exe)")
    if(NOT DXC_EXECUTABLE)
        find_program(_XWE_DXC_DISCOVERED NAMES dxc dxc.exe
            HINTS "$ENV{DXC_PATH}" "C:/XWe0.2/cmp-utils/dx/bin/x64")
        set(DXC_EXECUTABLE "${_XWE_DXC_DISCOVERED}")
    endif()
    if(NOT DXC_EXECUTABLE OR NOT EXISTS "${DXC_EXECUTABLE}")
        set(XWE_DXC_AVAILABLE OFF)
        message(WARNING "DXC unavailable: skipping shader-dependent xwe_dx engine target; standalone xwedx12 backend remains available.")
    else()
        set(XWE_DXC_AVAILABLE ON)
    endif()
    if(XWE_DXC_AVAILABLE)

    set(XWE_SHADER_OUTPUT_DIR "${CMAKE_BINARY_DIR}/engine/shaders")
    set(XWE_SHADER_OUTPUTS)
    function(xwe_compile_shader source entry profile output_name)
        set(output "${XWE_SHADER_OUTPUT_DIR}/${output_name}")
        add_custom_command(
            OUTPUT "${output}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${XWE_SHADER_OUTPUT_DIR}"
            COMMAND "${DXC_EXECUTABLE}" -E "${entry}" -T "${profile}" -Fo "${output}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${source}"
            DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${source}"
            COMMENT "DXC ${profile}: ${source}"
            VERBATIM)
        set(XWE_SHADER_OUTPUTS ${XWE_SHADER_OUTPUTS} "${output}" PARENT_SCOPE)
    endfunction()

    xwe_compile_shader(mesh_vs.hlsl VSMain vs_6_0 mesh_vs.hlsl.cso)
    xwe_compile_shader(mesh_ps.hlsl PSMain ps_6_0 mesh_ps.hlsl.cso)
    xwe_compile_shader(upscale_vs.hlsl VSMain vs_6_0 upscale_vs.hlsl.cso)
    xwe_compile_shader(upscale_ps.hlsl PSMain ps_6_0 upscale_ps.hlsl.cso)
    xwe_compile_shader(physics/PhysicsIntegrate.hlsl CSMain cs_6_0 physics_integrate.dxil)
    xwe_compile_shader(occlusion/HZBReduce.hlsl CSMain cs_6_0 hzb_reduce.dxil)

    set(XWE_PATH_TRACE_OUTPUT "${XWE_SHADER_OUTPUT_DIR}/pathtrace.dxil")
    add_custom_command(
        OUTPUT "${XWE_PATH_TRACE_OUTPUT}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${XWE_SHADER_OUTPUT_DIR}"
        COMMAND "${DXC_EXECUTABLE}" -T lib_6_3 -Fo "${XWE_PATH_TRACE_OUTPUT}"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/pathtrace.hlsl"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/pathtrace.hlsl"
        COMMENT "DXC lib_6_3: pathtrace.hlsl"
        VERBATIM)
    list(APPEND XWE_SHADER_OUTPUTS "${XWE_PATH_TRACE_OUTPUT}")

    set(XWE_HYBRID_DEFERRED_OUTPUT "${XWE_SHADER_OUTPUT_DIR}/hybrid_deferred.dxil")
    add_custom_command(
        OUTPUT "${XWE_HYBRID_DEFERRED_OUTPUT}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${XWE_SHADER_OUTPUT_DIR}"
        COMMAND "${DXC_EXECUTABLE}" -T lib_6_5 -Fo "${XWE_HYBRID_DEFERRED_OUTPUT}"
                "${CMAKE_CURRENT_SOURCE_DIR}/shaders/hybrid_deferred.hlsl"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/hybrid_deferred.hlsl"
        COMMENT "DXC lib_6_5: hybrid_deferred.hlsl"
        VERBATIM)
    list(APPEND XWE_SHADER_OUTPUTS "${XWE_HYBRID_DEFERRED_OUTPUT}")
    add_custom_target(xwe_shaders DEPENDS ${XWE_SHADER_OUTPUTS})

    set(XWE_DX_SOURCES
        src/engine.cpp
        src/dx12_features.cpp
        src/dxr_pipeline.cpp
        src/pso_cache.cpp
        src/dx12/DX12AccelerationStructure.cpp
        src/dx12/DX12Ctx.cpp
        src/dx12/DX12GBuffer.cpp
        src/dx12/DX12DeferredPipeline.cpp
        src/dx12/DX12HZBBuilder.cpp
        src/dx12/DX12Materail.cpp
        src/dx12/DX12PiplineStateObject.cpp
        src/dx12/DX12RaytracingApi.cpp
        src/dx12/DX12RaytracingDispatch.cpp
        src/dx12/DX12RaytracingRenderer.cpp
        src/dx12/DX12RendererApi.cpp
        src/dx12/DX12Renderer.cpp
        src/storage/DirectStorage.cpp
        src/dx12/DX12RendererStateObject.cpp
        src/dx12/DX12Shader.cpp
        src/dx12/DX12ShaderBindingTable.cpp
        src/dx12/DX12Texture.cpp
        src/dx12/DX12TextureUpload.cpp
        src/rendering/upscaling/FSR3Loader.cpp)

    add_library(xwe_dx ${XWE_LIBRARY_TYPE} ${XWE_DX_SOURCES})
    target_compile_definitions(xwe_dx PRIVATE XWE_RENDER_BUILD)
    set_target_properties(xwe_dx PROPERTIES OUTPUT_NAME xwe_dx_engine)
    add_dependencies(xwe_dx xwe_shaders)
    target_include_directories(xwe_dx
        PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_definitions(xwe_dx PRIVATE
        ${FX3_COMMON_DEFINITIONS} XWE_RENDER_BUILD
        XWE_DX_BUILD
        XWE_SHADER_DIR=L"$<TARGET_FILE_DIR:xwe_dx>/shaders"
        $<$<BOOL:${XWE_ENABLE_FSR3}>:FX3_ENABLE_FSR3>
        $<$<AND:$<BOOL:${XWE_ENABLE_DEBUG_LAYER}>,$<CONFIG:Debug>>:XWE_DEBUG>)
    target_compile_features(xwe_dx PUBLIC cxx_std_20)
    target_link_libraries(xwe_dx PRIVATE d3d12 dxgi dxguid d3dcompiler dxcompiler)

    endif() # DXC-dependent shader engine

  # Game 0 is a standalone Win32 executable and does not depend on DXC/shader compilation.
  if(WIN32 AND XWE_BUILD_DX12_BACKEND AND XWE_BUILD_GAME0)
    file(GLOB XWE_GAME0_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/game/0/*.cpp")
    add_executable(xwe_game0 WIN32
        ${XWE_GAME0_SOURCES}
        src/dx12/DX12Renderer.cpp)
    target_include_directories(xwe_game0 PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/game/0")
    target_compile_definitions(xwe_game0 PRIVATE ${FX3_COMMON_DEFINITIONS})
    target_compile_features(xwe_game0 PRIVATE cxx_std_20)
    target_link_libraries(xwe_game0 PRIVATE d3d12 dxgi dxguid d3dcompiler)
    if(MSVC)
        target_compile_options(xwe_game0 PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()
  endif()

  if(WIN32 AND TARGET xwe_dx AND XWE_BUILD_DEFERRED_GAME_SAMPLE)
    add_executable(xwe_deferred_game WIN32 samples/deferred_game/main.cpp)
    target_include_directories(xwe_deferred_game PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(xwe_deferred_game PRIVATE cxx_std_20)
    target_compile_definitions(xwe_deferred_game PRIVATE ${FX3_COMMON_DEFINITIONS})
    target_link_libraries(xwe_deferred_game PRIVATE xwe_dx)
  endif()
  endif() # Optional DX12 backend set

  if(WIN32 AND XWE_BUILD_DX12_BACKEND)
    add_library(xwedx12 ${XWE_LIBRARY_TYPE} src/dx12/DX12BackendPlugin.cpp src/dx12/DX12CutscenePresenter.cpp)
    set_target_properties(xwedx12 PROPERTIES OUTPUT_NAME xwedx12 PREFIX "")
    target_include_directories(xwedx12 PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_definitions(xwedx12 PRIVATE XWE_RENDER_BUILD)
    target_compile_features(xwedx12 PUBLIC cxx_std_20)
    target_link_libraries(xwedx12 PRIVATE d3d12 dxgi)
  endif() # standalone DX12 plugin

    option(XWE_BUILD_OS_ABI_TESTS "Build Common OS ABI/STL smoke test" OFF)
    if(XWE_BUILD_OS_ABI_TESTS)
        enable_testing()
        add_executable(xwe_os_abi_smoke tests/hal/CommonOSABISmoke.cpp)
        target_include_directories(xwe_os_abi_smoke PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_os_abi_smoke PRIVATE cxx_std_20)
        target_link_libraries(xwe_os_abi_smoke PRIVATE xwehal)
        add_test(NAME xwe_common_os_abi_stl_smoke COMMAND xwe_os_abi_smoke)
    endif()

    # OS-facing ABI implementation. Renderer and engine modules consume this
    # interface instead of embedding platform loader calls.
    add_library(xwehal ${XWE_LIBRARY_TYPE} src/hal/XWeHAL.cpp src/hal/CommonOSABI.cpp)
    set_target_properties(xwehal PROPERTIES OUTPUT_NAME xwehal PREFIX "")
    target_include_directories(xwehal PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_definitions(xwehal PRIVATE XWE_HAL_BUILD)
    target_compile_features(xwehal PUBLIC cxx_std_20)
    if(UNIX)
        target_link_libraries(xwehal PRIVATE ${CMAKE_DL_LIBS})
    endif()

    # Public native C++ SDK: module ABI, DLL loader and engine service registry.
    add_library(xwe_sdk ${XWE_LIBRARY_TYPE} src/sdk/EngineSDK.cpp src/sdk/CApi.cpp)
    target_include_directories(xwe_sdk PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_definitions(xwe_sdk PRIVATE
        ${FX3_COMMON_DEFINITIONS} XWE_SDK_BUILD)
    target_compile_features(xwe_sdk PUBLIC cxx_std_20)
    target_link_libraries(xwe_sdk PRIVATE xwehal)
    if(MSVC)
        target_compile_options(xwe_sdk PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()

    if(WIN32 AND TARGET xwe_dx)
    add_library(xwe_core ${XWE_LIBRARY_TYPE} src/xwe_application.cpp)
    target_include_directories(xwe_core PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_definitions(xwe_core PRIVATE
        ${FX3_COMMON_DEFINITIONS} XWE_BUILD_DLL)
    target_compile_features(xwe_core PUBLIC cxx_std_20)
    target_link_libraries(xwe_core PRIVATE xwe_dx)

    if(MSVC)
        foreach(target IN ITEMS xwe_dx xwe_core)
            target_compile_options(${target} PRIVATE /W4 /permissive- /Zc:__cplusplus)
        endforeach()
    endif()

    if(NOT XWE_BUILD_STATIC_ENGINE)
      add_custom_command(TARGET xwe_core POST_BUILD
          COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                  "$<TARGET_FILE:xwe_core>" "$<TARGET_FILE_DIR:xwe_core>/xwe_engine.dll"
          COMMENT "Creating legacy xwe_engine.dll compatibility copy"
          VERBATIM)
    endif()

    endif() # xwe_core is currently a Win32/DX12 application host

    # Native-call script runtime. Game scripts invoke registered engine natives by name.
    add_library(xwe_script ${XWE_LIBRARY_TYPE}
        src/scripting/NativeRegistry.cpp
        src/scripting/Compiler.cpp
        src/scripting/BinaryModule.cpp
        src/scripting/VirtualMachine.cpp
        src/scripting/EngineScriptSDK.cpp
        src/scripting/WeaponNatives.cpp
        src/scripting/MissionNativeBindings.cpp
        src/scripting/MissionScriptDispatcher.cpp
        src/scripting/LuaMissionCompiler.cpp)
    target_include_directories(xwe_script PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_definitions(xwe_script PRIVATE
        ${FX3_COMMON_DEFINITIONS} XWE_SCRIPT_BUILD)
    if(XWE_BUILD_STATIC_ENGINE)
        target_compile_definitions(xwe_script PUBLIC XWE_SCRIPT_STATIC)
    endif()
    target_compile_features(xwe_script PUBLIC cxx_std_20)
    if(XWE_ENABLE_LUA54)
        target_sources(xwe_script PRIVATE src/scripting/LuaMissionRuntime.cpp)
        target_compile_definitions(xwe_script PRIVATE XWE_ENABLE_LUA54=1)
        target_link_libraries(xwe_script PRIVATE xwe_lua_mission_sdk)
    else()
        target_sources(xwe_script PRIVATE src/scripting/LuaMissionRuntimeStub.cpp)
    endif()

    option(XWE_BUILD_SCRIPT_C_ABI "Build stable C DLL ABI for mission bytecode" ON)
    if(XWE_BUILD_SCRIPT_C_ABI)
        add_library(xwe_script_c ${XWE_LIBRARY_TYPE} src/scripting/ScriptCABI.cpp)
        target_include_directories(xwe_script_c PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
        target_compile_definitions(xwe_script_c PRIVATE XWE_SCRIPT_C_ABI_BUILD)
        target_compile_features(xwe_script_c PUBLIC cxx_std_20)
        target_link_libraries(xwe_script_c PRIVATE xwe_script)
        set_target_properties(xwe_script_c PROPERTIES OUTPUT_NAME xwe_script_c)
    endif()
    if(MSVC)
        target_compile_options(xwe_script PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()

    if(XWE_BUILD_SCRIPT_TESTS)
        enable_testing()
        add_executable(xwe_script_smoke tests/scripting/XwsSdkSmoke.cpp)
        target_include_directories(xwe_script_smoke PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_script_smoke PRIVATE cxx_std_20)
        target_link_libraries(xwe_script_smoke PRIVATE xwe_script)
        add_test(NAME xwe_script_sdk_smoke COMMAND xwe_script_smoke)

    endif()

    option(XWE_BUILD_WORLD_TESTS "Build world partition smoke test" OFF)
    if(XWE_BUILD_WORLD_TESTS)
        enable_testing()
        add_executable(xwe_world_partition_smoke
            tests/world/WorldPartitionSmoke.cpp
            src/world/WorldPartition.cpp)
        target_include_directories(xwe_world_partition_smoke PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_world_partition_smoke PRIVATE cxx_std_20)
        add_test(NAME xwe_world_partition_lifecycle COMMAND xwe_world_partition_smoke)

        add_executable(xwe_neighborhood_planner_smoke tests/world/NeighborhoodPlannerSmoke.cpp)
        target_include_directories(xwe_neighborhood_planner_smoke PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_neighborhood_planner_smoke PRIVATE cxx_std_20)
        add_test(NAME xwe_neighborhood_planner COMMAND xwe_neighborhood_planner_smoke)

        add_executable(xwe_world_scene_smoke
            tests/world/WorldSceneSmoke.cpp
            src/world/XWeWorldScene.cpp
            src/world/WorldPartition.cpp)
        target_include_directories(xwe_world_scene_smoke PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_world_scene_smoke PRIVATE cxx_std_20)
        target_compile_definitions(xwe_world_scene_smoke PRIVATE XWE_WORLD_BUILD)
        add_test(NAME xwe_world_scene_runtime COMMAND xwe_world_scene_smoke)
    endif()

    option(XWE_BUILD_SDK_TESTS "Build native Engine SDK smoke test" OFF)
    if(XWE_BUILD_SDK_TESTS)
        enable_testing()
        add_executable(xwe_sdk_smoke tests/sdk/EngineSDKSmoke.cpp)
        target_include_directories(xwe_sdk_smoke PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_sdk_smoke PRIVATE cxx_std_20)
        target_link_libraries(xwe_sdk_smoke PRIVATE xwe_sdk)
        add_test(NAME xwe_native_sdk_smoke COMMAND xwe_sdk_smoke)
    endif()

    if(WIN32)
        add_library(xwedx11 ${XWE_LIBRARY_TYPE} src/dx11/DX11Backend.cpp src/dx11/DX11Renderer.cpp src/dx11/DX11Raytracing.cpp src/dx11/FSR1Upscaler.cpp src/dx11/DX11CutscenePlayer.cpp)
        set_target_properties(xwedx11 PROPERTIES OUTPUT_NAME xwedx11 PREFIX "")
        target_include_directories(xwedx11 PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
        target_compile_definitions(xwedx11 PRIVATE XWE_RENDER_BUILD)
        target_compile_features(xwedx11 PUBLIC cxx_std_20)
        target_link_libraries(xwedx11 PRIVATE d3d11 dxgi d3dcompiler)
    endif()

    # Backend-independent RHI ABI. Concrete render backends depend on this module.
    if(WIN32)
        set(XWE_RENDER_LOADER_SOURCE src/rendering/RenderBackend.cpp)
    else()
        set(XWE_RENDER_LOADER_SOURCE src/rendering/RenderBackendPortable.cpp)
    endif()
    add_library(xwe_render ${XWE_LIBRARY_TYPE} ${XWE_RENDER_LOADER_SOURCE})
    target_include_directories(xwe_render PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_definitions(xwe_render
        PRIVATE XWE_RENDER_BUILD
        PUBLIC $<$<BOOL:${XWE_BUILD_STATIC_ENGINE}>:XWE_RENDER_STATIC>)
    target_compile_features(xwe_render PUBLIC cxx_std_20)
    set_target_properties(xwe_render PROPERTIES OUTPUT_NAME xwerender PREFIX "")
    target_link_libraries(xwe_render PRIVATE xwehal)
    add_library(xwe_resource ${XWE_LIBRARY_TYPE} src/rendering/Resource.cpp src/rendering/ResidencyBudget.cpp)
    set_target_properties(xwe_resource PROPERTIES OUTPUT_NAME xweresource PREFIX "")
    target_include_directories(xwe_resource PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_definitions(xwe_resource PRIVATE XWE_RESOURCE_BUILD)
    target_compile_features(xwe_resource PUBLIC cxx_std_20)
    target_link_libraries(xwe_resource PRIVATE xwerender xwehal)

    # Game-facing renderer facade: one stable ABI over D3D12/D3D11/Vulkan/WebGPU plugins.
    # The facade is static; xwerender remains the module loader/ABI implementation.
    add_library(xwe_game_renderer STATIC src/game/XWeGameRenderer.cpp)
    target_include_directories(xwe_game_renderer PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_features(xwe_game_renderer PUBLIC cxx_std_20)
    target_link_libraries(xwe_game_renderer PUBLIC xwerender)
    if(MSVC)
        target_compile_options(xwe_game_renderer PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()

    option(XWE_BUILD_RESOURCE_SAMPLE "Build config-driven renderer resource sample" OFF)
    if(XWE_BUILD_RESOURCE_SAMPLE)
        add_executable(xwe_resource_sample samples/RendererConfig/main.cpp)
        target_include_directories(xwe_resource_sample PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_resource_sample PRIVATE cxx_std_20)
        target_link_libraries(xwe_resource_sample PRIVATE xwe_resource)
    endif()

    # XML-driven world scene / chunk streaming module.
    add_library(xwe_worldstream ${XWE_LIBRARY_TYPE}
        src/world/WorldPartition.cpp
        src/world/XWeWorldScene.cpp)
    set_target_properties(xwe_worldstream PROPERTIES OUTPUT_NAME xwe_worldstream)
    target_include_directories(xwe_worldstream PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_definitions(xwe_worldstream PRIVATE XWE_WORLD_BUILD)
    target_compile_features(xwe_worldstream PUBLIC cxx_std_20)
    if(MSVC)
        target_compile_options(xwe_worldstream PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()

    option(XWE_BUILD_AUDIO "Build XWe Win32 audio module" ON)
    if(XWE_BUILD_AUDIO)
    # Renderer-independent audio mixer and platform output.
    find_package(Vorbis QUIET)
    add_library(xwe_audio ${XWE_LIBRARY_TYPE} src/audio/AudioEngine.cpp src/audio/XWeTrack.cpp)
    target_include_directories(xwe_audio PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_definitions(xwe_audio PRIVATE XWE_DX_BUILD)
    target_compile_features(xwe_audio PUBLIC cxx_std_20)
    if(Vorbis_FOUND AND TARGET Vorbis::vorbisfile)
        target_compile_definitions(xwe_audio PRIVATE XWE_HAS_VORBISFILE)
        target_link_libraries(xwe_audio PRIVATE Vorbis::vorbisfile)
    else()
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            pkg_check_modules(VORBISFILE QUIET IMPORTED_TARGET vorbisfile)
            if(TARGET PkgConfig::VORBISFILE)
                target_compile_definitions(xwe_audio PRIVATE XWE_HAS_VORBISFILE)
                target_link_libraries(xwe_audio PRIVATE PkgConfig::VORBISFILE)
            endif()
        endif()
    endif()
    if(WIN32)
        target_link_libraries(xwe_audio PRIVATE ole32 uuid)
    endif()
    if(MSVC)
        target_compile_options(xwe_audio PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()

    option(XWE_BUILD_AUDIO_TESTS "Build XWe audio module smoke test" OFF)
    if(XWE_BUILD_AUDIO_TESTS)
        enable_testing()
        add_executable(xwe_audio_smoke tests/audio/AudioEngineSmoke.cpp)
        target_include_directories(xwe_audio_smoke PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_audio_smoke PRIVATE cxx_std_20)
        target_link_libraries(xwe_audio_smoke PRIVATE xwe_audio)
        add_test(NAME xwe_audio_smoke COMMAND xwe_audio_smoke)
    endif()

    endif() # Optional audio module

    # Renderer-neutral gameplay services are available on every host OS.
    # Portable asset DLL: built-in OBJ parser and optional libpng backend.
    find_package(PNG QUIET)
    add_library(xwe_assets ${XWE_LIBRARY_TYPE} src/assets/ObjLoader.cpp src/assets/PngImageLoader.cpp src/assets/XWTX.cpp src/assets/MipChain.cpp)
    target_include_directories(xwe_assets PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_features(xwe_assets PUBLIC cxx_std_20)
    target_compile_definitions(xwe_assets PRIVATE XWE_ASSETS_BUILD)
    if(XWE_BUILD_STATIC_ENGINE)
        target_compile_definitions(xwe_assets PUBLIC XWE_ASSETS_STATIC)
    endif()
    if(PNG_FOUND)
        target_compile_definitions(xwe_assets PRIVATE XWE_HAS_LIBPNG)
        target_link_libraries(xwe_assets PRIVATE PNG::PNG)
        if(WIN32)
            # Copy transitive runtime DLLs (libpng and zlib) next to xwe_assets.
            # TARGET_RUNTIME_DLLS is available in CMake 3.21+ (project minimum is 3.24).
            add_custom_command(TARGET xwe_assets POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                        $<TARGET_RUNTIME_DLLS:xwe_assets> "$<TARGET_FILE_DIR:xwe_assets>"
                COMMAND_EXPAND_LISTS
                COMMENT "Deploying libpng runtime DLLs beside xwe_assets"
                VERBATIM)
        endif()
    endif()

    option(XWE_BUILD_PNG_TO_XWTX "Build PNG-to-native-XWTX converter" ON)
    if(XWE_BUILD_PNG_TO_XWTX AND PNG_FOUND)
        add_executable(png_to_xwtx tools/png_to_xwtx.cpp)
        target_include_directories(png_to_xwtx PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(png_to_xwtx PRIVATE cxx_std_20)
        target_link_libraries(png_to_xwtx PRIVATE xwe_assets PNG::PNG)
    elseif(XWE_BUILD_PNG_TO_XWTX)
        message(WARNING "png_to_xwtx disabled: libpng was not found.")
    endif()

    option(XWE_BUILD_PNG_TO_XWTX_V2 "Build PNG to BC7 XWTX v2 converter (DirectXTex)" ON)
    if(XWE_BUILD_PNG_TO_XWTX_V2 AND WIN32 AND PNG_FOUND)
        find_package(DirectXTex CONFIG QUIET)
        set(_XWE_DXTEX_TARGET "")
        foreach(_candidate IN ITEMS DirectXTex DirectXTex::DirectXTex Microsoft::DirectXTex)
            if(TARGET ${_candidate})
                set(_XWE_DXTEX_TARGET ${_candidate})
                break()
            endif()
        endforeach()
        if(_XWE_DXTEX_TARGET)
            add_executable(png_to_xwtx_v2 tools/png_to_xwtx_v2.cpp)
            target_include_directories(png_to_xwtx_v2 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
            target_compile_features(png_to_xwtx_v2 PRIVATE cxx_std_20)
            target_link_libraries(png_to_xwtx_v2 PRIVATE xwe_assets PNG::PNG ${_XWE_DXTEX_TARGET})
        else()
            message(WARNING "png_to_xwtx_v2 omitted: DirectXTex package/target not found. Install vcpkg directxtex or disable XWE_BUILD_PNG_TO_XWTX_V2.")
        endif()
    elseif(XWE_BUILD_PNG_TO_XWTX_V2)
        message(WARNING "png_to_xwtx_v2 requires Windows and libpng.")
    endif()

    option(XWE_BUILD_ASSET_TESTS "Build OBJ triangle-soup loader smoke test" OFF)
    if(XWE_BUILD_ASSET_TESTS)
        enable_testing()
        add_executable(xwe_asset_smoke tests/assets/AssetSmoke.cpp)
        target_link_libraries(xwe_asset_smoke PRIVATE xwe_assets)
        target_compile_features(xwe_asset_smoke PRIVATE cxx_std_20)
        add_test(NAME xwe_asset_validation_smoke COMMAND xwe_asset_smoke)
    endif()

    add_library(xwe_gameplay ${XWE_LIBRARY_TYPE}
        src/world/WorldPartition.cpp
        src/gameplay/World.cpp
        src/gameplay/PhysicsObjectRegistry.cpp
        src/gameplay/WeaponSystem.cpp
        src/gameplay/AmmoSystem.cpp
        src/gameplay/BodyArmor.cpp
        src/animation/XWeEuphoriaController.cpp
        src/animation/XWeActiveRagdoll.cpp
        src/animation/XWeHumanBiomechanics.cpp
        src/animation/XWeHumanRagdollAdapter.cpp
        src/animation/XWeNeuralNetwork.cpp
        src/animation/XWeCharacterSimulation.cpp
        src/gameplay/MetaCatalog.cpp
        src/gameplay/ArmorMetaLoader.cpp
        src/gameplay/AmmoMetaLoader.cpp
        src/platform/NativeFileSystem.cpp
        src/platform/NativePlatform.cpp)
    target_include_directories(xwe_gameplay PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_definitions(xwe_gameplay PRIVATE XWE_GAMEPLAY_BUILD)
    target_compile_features(xwe_gameplay PUBLIC cxx_std_20)
    target_link_libraries(xwe_gameplay PRIVATE xwehal)
    target_link_libraries(xwe_script PRIVATE xwe_gameplay)
    if(TARGET xwe_game0)
        target_link_libraries(xwe_game0 PRIVATE xwe_gameplay)
        if(TARGET xwe_assets)
            target_link_libraries(xwe_game0 PRIVATE xwe_assets)
            if(WIN32 AND PNG_FOUND)
                add_custom_command(TARGET xwe_game0 POST_BUILD
                    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                            $<TARGET_RUNTIME_DLLS:xwe_game0> "$<TARGET_FILE_DIR:xwe_game0>"
                    COMMAND_EXPAND_LISTS
                    COMMENT "Deploying game runtime DLLs including libpng/zlib"
                    VERBATIM)
            endif()
        endif()
    endif()
    if(TARGET xwe_game0)
        target_link_libraries(xwe_game0 PRIVATE xwe_gameplay)
    endif()
    if(MSVC)
        target_compile_options(xwe_gameplay PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()

    # Standalone custom DX12 compute physics module; no external physics SDK.
    if(WIN32 AND XWE_BUILD_DX12_BACKEND)
    add_library(xwe_physics_dx12 STATIC
        src/physics/dx12/DX12ComputePhysicsBackend.cpp
        src/physics/DX12PhysicsWorld.cpp)
    target_include_directories(xwe_physics_dx12 PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(xwe_physics_dx12 PRIVATE ${FX3_COMMON_DEFINITIONS})
    target_compile_features(xwe_physics_dx12 PUBLIC cxx_std_20)
    target_link_libraries(xwe_physics_dx12 PUBLIC xwe_gameplay PRIVATE d3d12 dxgi d3dcompiler)
    if(MSVC)
        target_compile_options(xwe_physics_dx12 PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()

    endif() # D3D12 physics

    option(XWE_BUILD_PHYSICS_SANDBOX "Build the DX12 compute physics starter app" OFF)
    if(XWE_BUILD_PHYSICS_SANDBOX)
        add_executable(xwe_physics_sandbox WIN32 samples/PhysicsSandbox/main.cpp)
        target_include_directories(xwe_physics_sandbox PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_definitions(xwe_physics_sandbox PRIVATE ${FX3_COMMON_DEFINITIONS})
        target_compile_features(xwe_physics_sandbox PRIVATE cxx_std_20)
        target_link_libraries(xwe_physics_sandbox PRIVATE xwe_core xwe_physics_dx12)
        if(MSVC)
            target_compile_options(xwe_physics_sandbox PRIVATE /W4 /permissive- /Zc:__cplusplus)
        endif()
    endif()

    if(WIN32)
    option(XWE_BUILD_EDITOR "Build the FX3 editor (Qt6 when available, native Win32 fallback otherwise)" ON)
    if(XWE_BUILD_EDITOR AND TARGET xwe_dx)
        find_package(Qt6 QUIET COMPONENTS Widgets)
        if(Qt6_FOUND)
            add_executable(xwe_editor WIN32 tools/editor_qt/main.cpp)
            target_link_libraries(xwe_editor PRIVATE Qt6::Widgets xwe_dx d3d12 dxgi dxguid)
            message(STATUS "FX3 editor: Qt6 Widgets implementation")
        else()
            add_executable(xwe_editor WIN32 tools/editor/main.cpp)
            target_link_libraries(xwe_editor PRIVATE xwe_dx d3d12 dxgi dxguid)
            message(WARNING "Qt6 Widgets was not found. Building the native Win32 C++ editor fallback. Install Qt6 to use the Qt editor.")
        endif()
        target_compile_definitions(xwe_editor PRIVATE ${FX3_COMMON_DEFINITIONS})
        target_compile_features(xwe_editor PRIVATE cxx_std_20)
        if(MSVC)
            target_compile_options(xwe_editor PRIVATE /W4 /permissive- /Zc:__cplusplus)
        endif()
    elseif(XWE_BUILD_EDITOR)
        message(WARNING "FX3 editor skipped because shader-dependent xwe_dx target is unavailable (DXC missing or DX12 engine disabled).")
    endif()
    endif() # Win32 editor option scope

    option(XWE_BUILD_EUPHORIA_TESTS "Build Euphoria character response smoke test" OFF)
    if(XWE_BUILD_EUPHORIA_TESTS)
        enable_testing()
        add_executable(xwe_euphoria_smoke tests/animation/EuphoriaSmoke.cpp)
        target_include_directories(xwe_euphoria_smoke PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_euphoria_smoke PRIVATE cxx_std_20)
        target_link_libraries(xwe_euphoria_smoke PRIVATE xwe_gameplay)
        add_test(NAME xwe_euphoria_response_smoke COMMAND xwe_euphoria_smoke)
        # Standalone regression target avoids unrelated gameplay modules.
        add_executable(xwe_active_ragdoll_regression
            tests/animation/ActiveRagdollRegression.cpp
            src/animation/XWeActiveRagdoll.cpp
            src/animation/XWeEuphoriaController.cpp)
        target_include_directories(xwe_active_ragdoll_regression PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_definitions(xwe_active_ragdoll_regression PRIVATE XWE_WORLD_BUILD)
        target_compile_features(xwe_active_ragdoll_regression PRIVATE cxx_std_20)
        add_test(NAME xwe_active_ragdoll_regression COMMAND xwe_active_ragdoll_regression)
    endif()

    option(XWE_BUILD_PHYSICS_TESTS "Build custom physics object registry smoke test" OFF)
    if(XWE_BUILD_PHYSICS_TESTS)
        enable_testing()
        add_executable(xwe_physics_registry_smoke tests/gameplay/PhysicsObjectRegistrySmoke.cpp)
        target_include_directories(xwe_physics_registry_smoke PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_physics_registry_smoke PRIVATE cxx_std_20)
        target_link_libraries(xwe_physics_registry_smoke PRIVATE xwe_gameplay)
        add_test(NAME xwe_physics_registry_smoke COMMAND xwe_physics_registry_smoke)
    endif()

    option(XWE_BUILD_WEAPON_TESTS "Build XWe weapon system smoke test" OFF)
    if(XWE_BUILD_WEAPON_TESTS)
        enable_testing()
        add_executable(xwe_weapon_smoke tests/gameplay/WeaponSystemSmoke.cpp)
        target_include_directories(xwe_weapon_smoke PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_features(xwe_weapon_smoke PRIVATE cxx_std_20)
        target_link_libraries(xwe_weapon_smoke PRIVATE xwe_gameplay)
        add_test(NAME xwe_weapon_system_smoke COMMAND xwe_weapon_smoke)
        set_tests_properties(xwe_weapon_system_smoke PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()

    option(XWE_BUILD_GAMEPLAY_TESTS "Build lightweight XWe gameplay smoke tests" OFF)
    if(XWE_BUILD_GAMEPLAY_TESTS)
        enable_testing()
        add_executable(xwe_gameplay_smoke tests/gameplay/WorldSmoke.cpp)
        target_include_directories(xwe_gameplay_smoke PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_compile_definitions(xwe_gameplay_smoke PRIVATE ${FX3_COMMON_DEFINITIONS})
        target_compile_features(xwe_gameplay_smoke PRIVATE cxx_std_20)
        target_link_libraries(xwe_gameplay_smoke PRIVATE xwe_gameplay)
        add_test(NAME xwe_gameplay_world_smoke COMMAND xwe_gameplay_smoke)
    endif()

    if(UNIX)
        target_link_libraries(xwe_render PRIVATE ${CMAKE_DL_LIBS})
    endif()

    option(XWE_BUILD_VULKAN_BACKEND "Build the Vulkan backend when the Vulkan SDK is available" ON)
    if(XWE_BUILD_VULKAN_BACKEND)
        find_package(Vulkan QUIET)
        if(Vulkan_FOUND)
            add_library(xwevk ${XWE_LIBRARY_TYPE} src/vulkan/VulkanBackend.cpp)
            set_target_properties(xwevk PROPERTIES OUTPUT_NAME xwevk PREFIX "")
            target_include_directories(xwevk PUBLIC
                "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
            target_compile_definitions(xwevk PRIVATE
                ${FX3_COMMON_DEFINITIONS} XWE_VK_BUILD
                PUBLIC $<$<BOOL:${XWE_BUILD_STATIC_ENGINE}>:XWE_VK_STATIC>)
            target_compile_features(xwevk PUBLIC cxx_std_20)
            target_link_libraries(xwevk PRIVATE Vulkan::Vulkan)
            if(MSVC)
                target_compile_options(xwevk PRIVATE /W4 /permissive- /Zc:__cplusplus)
            endif()
            message(STATUS "XWe Vulkan backend enabled")
        else()
            message(WARNING "Vulkan SDK not found: xwevk.dll will not be generated. Install the Vulkan SDK to enable it.")
        endif()
    endif()

    # Apple Vulkan provider: Vulkan loader/SDK backed by MoltenVK (Metal translation layer).
    if(APPLE)
        option(XWE_BUILD_MOLTENVK_BACKEND "Build Vulkan backend targeting MoltenVK on Apple platforms" ON)
        if(XWE_BUILD_MOLTENVK_BACKEND)
            find_package(Vulkan QUIET)
            if(Vulkan_FOUND)
                add_library(xwe_moltenvk ${XWE_LIBRARY_TYPE} src/vulkan/VulkanBackend.cpp)
                set_target_properties(xwe_moltenvk PROPERTIES OUTPUT_NAME xwe_moltenvk PREFIX "")
                target_include_directories(xwe_moltenvk PUBLIC
                    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
                target_compile_definitions(xwe_moltenvk PRIVATE XWE_VK_BUILD XWE_MOLTENVK_BUILD)
                target_compile_features(xwe_moltenvk PUBLIC cxx_std_20)
                target_link_libraries(xwe_moltenvk PRIVATE Vulkan::Vulkan)
                message(STATUS "XWe MoltenVK provider enabled (Vulkan loader must resolve MoltenVK at runtime)")
            else()
                message(WARNING "MoltenVK provider skipped: Vulkan SDK/loader package not found. Install Vulkan SDK for macOS or configure Vulkan_DIR.")
            endif()
        endif()
    endif()

    option(XWE_BUILD_WEBGPU_BACKEND "Build native WebGPU backend when SDK is available" ON)
    if(XWE_BUILD_WEBGPU_BACKEND)
        find_package(wgpu-native CONFIG QUIET)
        find_package(webgpu CONFIG QUIET)
        set(_XWE_WEBGPU_TARGET "")
        foreach(candidate IN ITEMS wgpu_native webgpu wgpu::wgpu_native webgpu::webgpu)
            if(TARGET ${candidate})
                set(_XWE_WEBGPU_TARGET ${candidate})
                break()
            endif()
        endforeach()

        if(_XWE_WEBGPU_TARGET)
            add_library(xwe_webgpu ${XWE_LIBRARY_TYPE} src/webgpu/WebGPUBackend.cpp)
            set_target_properties(xwe_webgpu PROPERTIES OUTPUT_NAME xwegpu PREFIX "")
            target_include_directories(xwe_webgpu PUBLIC
                "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
            target_compile_definitions(xwe_webgpu PRIVATE
                ${FX3_COMMON_DEFINITIONS} XWE_WEBGPU_BUILD)
            target_compile_features(xwe_webgpu PUBLIC cxx_std_20)
            target_link_libraries(xwe_webgpu PRIVATE ${_XWE_WEBGPU_TARGET})
            message(STATUS "XWe WebGPU backend enabled via ${_XWE_WEBGPU_TARGET}")
        else()
            find_path(XWE_WEBGPU_INCLUDE_DIR webgpu/webgpu.h)
            find_library(XWE_WEBGPU_LIBRARY NAMES wgpu_native webgpu dawn_webgpu)
            if(XWE_WEBGPU_INCLUDE_DIR AND XWE_WEBGPU_LIBRARY)
                add_library(xwe_webgpu ${XWE_LIBRARY_TYPE} src/webgpu/WebGPUBackend.cpp)
                set_target_properties(xwe_webgpu PROPERTIES OUTPUT_NAME xwegpu PREFIX "")
                target_include_directories(xwe_webgpu PRIVATE "${XWE_WEBGPU_INCLUDE_DIR}")
                target_include_directories(xwe_webgpu PUBLIC
                    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
                target_compile_definitions(xwe_webgpu PRIVATE
                    ${FX3_COMMON_DEFINITIONS} XWE_WEBGPU_BUILD)
                target_compile_features(xwe_webgpu PUBLIC cxx_std_20)
                target_link_libraries(xwe_webgpu PRIVATE "${XWE_WEBGPU_LIBRARY}")
                message(STATUS "XWe WebGPU backend enabled using discovered header/library")
            else()
                message(WARNING "Native WebGPU SDK not found: xwegpu module will not be built. Install wgpu-native or Dawn and configure XWE_WEBGPU_INCLUDE_DIR/XWE_WEBGPU_LIBRARY.")
            endif()
        endif()
    endif()

    if(WIN32)
    option(XWE_BUILD_CSHARP_RUNTIME "Build the native CoreCLR host adapter" OFF)
    if(XWE_BUILD_DOTNET_TARGETS AND XWE_BUILD_CSHARP_RUNTIME)
        add_library(xwe_managed_runtime ${XWE_LIBRARY_TYPE} src/managed/ManagedRuntime.cpp)
        target_include_directories(xwe_managed_runtime PUBLIC
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
        target_compile_definitions(xwe_managed_runtime PRIVATE
            ${FX3_COMMON_DEFINITIONS} XWE_MANAGED_RUNTIME_BUILD)
        target_compile_features(xwe_managed_runtime PUBLIC cxx_std_20)
        if(MSVC)
            target_compile_options(xwe_managed_runtime PRIVATE /W4 /permissive- /Zc:__cplusplus)
        endif()
    endif()

    if(XWE_BUILD_DOTNET_TARGETS AND XWE_BUILD_CSHARP_RUNTIME)
        find_program(XWE_DOTNET_EXECUTABLE NAMES dotnet)
        if(XWE_DOTNET_EXECUTABLE)
            add_custom_target(xwe_runtime_host_managed ALL
                COMMAND "${XWE_DOTNET_EXECUTABLE}" build
                        "${CMAKE_CURRENT_SOURCE_DIR}/managed/XWe.RuntimeHost/XWe.RuntimeHost.csproj"
                        --configuration $<CONFIG>
                        --output "${CMAKE_BINARY_DIR}/engine" --nologo
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                        "${CMAKE_CURRENT_SOURCE_DIR}/managed/XWe.RuntimeHost/RuntimeConfig.runtimeconfig.json"
                        "${CMAKE_BINARY_DIR}/engine/XWe.RuntimeHost.runtimeconfig.json"
                BYPRODUCTS "${CMAKE_BINARY_DIR}/engine/XWe.RuntimeHost.dll"
                COMMENT "Building managed XWe CoreCLR host support assembly"
                VERBATIM)
        else()
            message(WARNING "dotnet SDK not found: native CoreCLR host adapter builds, managed sample assembly is skipped.")
        endif()
    endif()

    endif() # Windows CoreCLR host

    if(XWE_BUILD_DOTNET_TARGETS AND XWE_BUILD_CSHARP)
        find_program(DOTNET_EXECUTABLE NAMES dotnet)
        if(DOTNET_EXECUTABLE)
            set(XWE_CS_PROJECT "${CMAKE_CURRENT_SOURCE_DIR}/managed/XWe.CS/XWe.CS.csproj")
            add_custom_target(xwe_cs ALL
                COMMAND "${DOTNET_EXECUTABLE}" build "${XWE_CS_PROJECT}"
                        --configuration $<CONFIG>
                        --output "${CMAKE_BINARY_DIR}/engine" --nologo
                BYPRODUCTS "${CMAKE_BINARY_DIR}/engine/xwe_cs.dll"
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                COMMENT "Building managed XWe C# API (xwe_cs.dll)"
                VERBATIM)
        else()
            message(WARNING "dotnet SDK not found: native DLLs will build; xwe_cs.dll is skipped.")
        endif()
    endif()
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/XWeBullet.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/XWeExternalModules.cmake")
# Optional Microsoft Gaming GDK 2610 SDK integration.
option(XWE_ENABLE_GDK_2610 "Enable Microsoft Gaming GDK 2610 SDK discovery and compile settings" OFF)
if(XWE_ENABLE_GDK_2610)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/XWeGDK.cmake")
    foreach(_gdk_target IN ITEMS xwe_dx xwedx12 xwe_game0 xwe_core xwe_editor xwehal)
        if(TARGET ${_gdk_target})
            target_link_libraries(${_gdk_target} PRIVATE XWe::GDK)
        endif()
    endforeach()
endif()

# Isolated Lua mission runtime test target. It deliberately avoids the full game
# engine graph so scripting can be compiled/tested even when unrelated render/audio
# modules are disabled or still under development.
if(XWE_BUILD_SCRIPT_TESTS AND XWE_ENABLE_LUA54)
    enable_testing()
    add_executable(xwe_lua_mission_unit
        tests/scripting/LuaMissionRuntimeTests.cpp
        src/scripting/NativeRegistry.cpp
        src/scripting/Compiler.cpp
        src/scripting/BinaryModule.cpp
        src/scripting/VirtualMachine.cpp
        src/scripting/MissionNativeBindings.cpp
        src/scripting/MissionScriptDispatcher.cpp
        src/scripting/LuaMissionCompiler.cpp
        src/scripting/LuaMissionRuntime.cpp)
    target_include_directories(xwe_lua_mission_unit PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(xwe_lua_mission_unit PRIVATE
        XWE_SCRIPT_STATIC XWE_ENABLE_LUA54=1)
    target_compile_features(xwe_lua_mission_unit PRIVATE cxx_std_20)
    target_link_libraries(xwe_lua_mission_unit PRIVATE xwe_lua_mission_sdk)
    add_test(NAME xwe_lua_mission_runtime_unit COMMAND xwe_lua_mission_unit)
endif()

# Aggregate native build entry point. Optional SDK-dependent targets are included
# only when their corresponding CMake options and dependencies are available.
add_custom_target(XWe_ALL_NATIVE)
set(_XWE_NATIVE_TARGETS
    xwe_moltenvk xwe_rhi_abi2 xwe_ral xwe_gdk_platform xwedx12_gdk FX3DX12 xwehal xwe_dx xwedx12 xwedx11 xwe_core xwe_sdk
    xwe_render xwe_resource xwe_game_renderer xwe_gameplay xwe_worldstream
    xwe_physics_dx12 xwe_physics_bullet xwe_editor xwe_script xwe_lua54 xwe_lua_mission xwe_lua_mission_sdk xwevk
    xwe_webgpu xwe_managed_runtime xwe_audio xwe_game0
    png_to_xwtx png_to_xwtx_v2 xwe_shaders
)
foreach(_target IN LISTS _XWE_NATIVE_TARGETS)
    if(TARGET ${_target})
        add_dependencies(XWe_ALL_NATIVE ${_target})
    endif()
endforeach()


foreach(target IN ITEMS xwe_moltenvk xwe_rhi_abi2 xwe_ral xwe_gdk_platform xwedx12_gdk FX3DX12 xwehal xwe_dx xwedx12 xwedx11 xwe_core xwe_sdk xwe_sdk_smoke xwe_render xwe_resource xwe_game_renderer xwe_gameplay xwe_euphoria_smoke xwe_worldstream xwe_weapon_smoke xwe_lua54 xwe_lua_mission xwe_lua_mission_sdk xwe_physics_dx12 xwe_physics_bullet xwe_physics_sandbox xwe_physics_registry_smoke xwe_editor xwe_script xwevk xwe_webgpu xwe_managed_runtime xwe_audio xwe_audio_smoke)
    if(TARGET ${target})
        set_target_properties(${target} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/engine"
            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/engine"
            ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
        foreach(config IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
            string(TOUPPER "${config}" config_upper)
            # Explicit per-config path prevents Visual Studio from appending
            # an extra Debug/Release directory.
            set_target_properties(${target} PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY_${config_upper} "${CMAKE_BINARY_DIR}/engine"
                LIBRARY_OUTPUT_DIRECTORY_${config_upper} "${CMAKE_BINARY_DIR}/engine"
                ARCHIVE_OUTPUT_DIRECTORY_${config_upper} "${CMAKE_BINARY_DIR}/lib/${config}")
        endforeach()
    endif()
endforeach()

# Rendering ABI v3 and portable shader transpiler foundation.
add_library(xwe_render_abi3 STATIC src/rendering/RenderingABI3.cpp src/rendering/ShaderTranspiler.cpp src/rendering/dx12/XslFrontend.cpp src/rendering/XSLRayTracing.cpp)
target_include_directories(xwe_render_abi3 PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
target_compile_features(xwe_render_abi3 PUBLIC cxx_std_20)
target_compile_definitions(xwe_render_abi3 PUBLIC XWE_RENDER_ABI3_STATIC PRIVATE XWE_RENDER_ABI3_BUILD)

# Stable backend-neutral Rendering Abstraction Layer (RAL) facade.
add_library(xwe_ral STATIC src/rendering/RAL.cpp)
target_include_directories(xwe_ral PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
target_compile_features(xwe_ral PUBLIC cxx_std_20)
target_compile_definitions(xwe_ral PUBLIC XWE_RAL_STATIC PRIVATE XWE_RAL_BUILD)
target_link_libraries(xwe_ral PUBLIC xwe_render_abi3)


# Portable unit tests for the parser and device-independent DXR descriptor checks.
include(CTest)
if(BUILD_TESTING)
    add_executable(xwe_rendering_tests tests/rendering/RenderingFrontendTests.cpp)
    target_include_directories(xwe_rendering_tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src/rendering")
    target_compile_features(xwe_rendering_tests PRIVATE cxx_std_20)
    target_link_libraries(xwe_rendering_tests PRIVATE xwe_render_abi3)
    add_test(NAME xwe_rendering_frontend_and_rt_validation COMMAND xwe_rendering_tests)
endif()


# Optional LLVM DirectX/DXIL backend toolchain integration.
option(XWE_ENABLE_LLVM_DXIL "Enable LLVM llc DirectX/DXIL toolchain discovery and helpers" OFF)
if(XWE_ENABLE_LLVM_DXIL)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/XWeLLVMDirectX.cmake")
endif()

# XSL -> HLSL source compiler CLI.
option(XWE_BUILD_SHADERC "Build the XSL-to-HLSL command-line transpiler" ON)
if(XWE_BUILD_SHADERC)
    add_executable(xwe_shaderc tools/xwe_shaderc.cpp)
    target_compile_features(xwe_shaderc PRIVATE cxx_std_20)
    target_link_libraries(xwe_shaderc PRIVATE xwe_render_abi3)
    set_target_properties(xwe_shaderc PROPERTIES OUTPUT_NAME "xwe-shaderc")
endif()


# Consolidated static Engine SDK targets, archive install rules and package helpers.
include("${CMAKE_CURRENT_SOURCE_DIR}/sdk/cmake/XWeEngineSDK.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/sdk/cmake/XWeSDKHeaders.cmake")

