# Optional Microsoft Gaming GDK 2610 integration.
# This configures SDK discovery/link settings; it does not by itself port Win32
# windowing, swapchain, input, packaging, or deployment code to Xbox.
if(NOT WIN32)
    message(FATAL_ERROR "Microsoft GDK integration is supported only from Windows host builds.")
endif()

set(XWE_GDK_ROOT "C:/Program Files (x86)/Microsoft GDK/261000"
    CACHE PATH "Microsoft Gaming GDK 2610 installation root")
set(XWE_GDK_INCLUDE_DIR "${XWE_GDK_ROOT}/windows/include"
    CACHE PATH "Microsoft GDK 2610 Windows headers")
set(XWE_GDK_LIBRARY_DIR "${XWE_GDK_ROOT}/windows/lib/x64"
    CACHE PATH "Microsoft GDK 2610 x64 libraries")
option(XWE_GDK_CONSOLE_TARGET "Build the GDK plugin for an Xbox console target (D3D12.x)" OFF)\nset(XWE_GDK_LIBRARIES "xgameruntime;xgameplatform" CACHE STRING
    "GDK runtime/platform libraries; override for the installed SDK")

if(NOT EXISTS "${XWE_GDK_INCLUDE_DIR}")
    message(FATAL_ERROR "GDK headers not found at '${XWE_GDK_INCLUDE_DIR}'. Set XWE_GDK_ROOT to your GDK 2610 install.")
endif()

add_library(xwe_gdk INTERFACE)
add_library(XWe::GDK ALIAS xwe_gdk)
target_include_directories(xwe_gdk INTERFACE "${XWE_GDK_INCLUDE_DIR}" "${XWE_GDK_INCLUDE_DIR}/gen9")
if(EXISTS "${XWE_GDK_LIBRARY_DIR}")
    target_link_directories(xwe_gdk INTERFACE "${XWE_GDK_LIBRARY_DIR}" "${XWE_GDK_ROOT}/xbox/lib/x64")
else()
    message(WARNING "GDK library directory not found: ${XWE_GDK_LIBRARY_DIR}; header/configuration integration only.")
endif()
if(XWE_GDK_LIBRARIES)
    target_link_libraries(xwe_gdk INTERFACE ${XWE_GDK_LIBRARIES})
endif()
target_compile_definitions(xwe_gdk INTERFACE
    XWE_GDK_ENABLED=1
    XWE_GDK_VERSION=2610
    WIN32_LEAN_AND_MEAN
    NOMINMAX)

message(STATUS "XWe: Microsoft GDK 2610 integration enabled (${XWE_GDK_ROOT})")

# Concrete GDK runtime/platform lifecycle module. Windowing and presentation are
# intentionally separate: Xbox uses platform-specific swapchain/input paths.
if(NOT TARGET xwe_gdk_platform)
    add_library(xwe_gdk_platform STATIC src/platform/gdk/GDKPlatform.cpp)
    target_include_directories(xwe_gdk_platform PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
    target_compile_features(xwe_gdk_platform PUBLIC cxx_std_20)
    target_compile_definitions(xwe_gdk_platform PRIVATE XWE_GDK_PLATFORM_BUILD XWE_GDK_ENABLED=1 XWE_GDK_VERSION=2610)
    target_link_libraries(xwe_gdk_platform PUBLIC XWe::GDK)
    set_property(TARGET xwe_gdk_platform PROPERTY VS_GLOBAL_GDKCrossPlatform "true")
    if(XWE_GDK_LIBRARIES)
        target_link_libraries(xwe_gdk_platform PUBLIC ${XWE_GDK_LIBRARIES})
    endif()
endif()

# Native GDK D3D12 backend plugin. Shares the renderer ABI and D3D12 device
# contract with desktop, but intentionally contains no HWND/swapchain code.
if(NOT TARGET xwedx12_gdk)
    add_library(xwedx12_gdk SHARED src/dx12/GDKDX12BackendPlugin.cpp)
    set_target_properties(xwedx12_gdk PROPERTIES OUTPUT_NAME "xwedx12_gdk" PREFIX "")
    target_include_directories(xwedx12_gdk PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(xwedx12_gdk PRIVATE cxx_std_20)
    target_compile_definitions(xwedx12_gdk PRIVATE XWE_RENDER_BUILD XWE_GDK_ENABLED=1 XWE_GDK_VERSION=2610)
    if(XWE_GDK_CONSOLE_TARGET)\n        target_link_libraries(xwedx12_gdk PRIVATE xwe_gdk_platform XWe::GDK d3d12_x)\n    else()\n        target_link_libraries(xwedx12_gdk PRIVATE xwe_gdk_platform XWe::GDK d3d12)\n    endif()
    set_property(TARGET xwedx12_gdk PROPERTY VS_GLOBAL_GDKCrossPlatform "true")
    if(MSVC)
        target_compile_options(xwedx12_gdk PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()
endif()
