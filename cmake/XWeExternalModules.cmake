# Optional third-party/game modules. Not part of the default engine build.
# Usage from a project CMakeLists:
#   include(${CMAKE_CURRENT_LIST_DIR}/cmake/XWeExternalModules.cmake)
#   xwe_add_external_module(my_plugin SOURCES plugin.cpp)
option(XWE_BUILD_EXTERNAL_MODULES "Build opt-in external ABI module DLLs" OFF)
function(xwe_add_external_module target)
    cmake_parse_arguments(ARG "" "" "SOURCES;INCLUDE_DIRS;LIBRARIES" ${ARGN})
    if(NOT ARG_SOURCES)
        message(FATAL_ERROR "xwe_add_external_module(${target}) requires SOURCES")
    endif()
    if(NOT XWE_BUILD_EXTERNAL_MODULES)
        message(STATUS "External module '${target}' registered but skipped (XWE_BUILD_EXTERNAL_MODULES=OFF)")
        return()
    endif()
    add_library(${target} MODULE ${ARG_SOURCES})
    target_include_directories(${target} PRIVATE
        "${PROJECT_SOURCE_DIR}/include" ${ARG_INCLUDE_DIRS})
    target_compile_definitions(${target} PRIVATE XWE_MODULE_BUILD)
    target_compile_features(${target} PRIVATE c_std_11 cxx_std_20)
    if(ARG_LIBRARIES)
        target_link_libraries(${target} PRIVATE ${ARG_LIBRARIES})
    endif()
    set_target_properties(${target} PROPERTIES
        PREFIX ""
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/engine/modules"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/engine/modules")
endfunction()
