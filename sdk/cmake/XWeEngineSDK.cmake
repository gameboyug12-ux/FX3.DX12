# XWe Engine SDK packaging helper.
# Included by the root CMakeLists after engine targets have been declared.

option(XWE_SDK_INSTALL "Enable install rules for static engine SDK archives and public headers" ON)

set(XWE_ENGINE_SDK_TARGETS
    xwe_ui_abi xwe_rhi_abi2 xwe_rhi2_null xwe_rhi2_d3d12_wrapper xwe_rhi2_metal_wrapper xwe_render_abi3 xwe_ral
    xwehal xwe_sdk xwe_core xwe_dx xwedx12 xwedx11 xwe_render
    xwe_resource xwe_assets xwe_game_renderer xwe_gameplay xwe_worldstream
    xwe_physics_dx12 xwe_physics_bullet xwe_script xwe_script_c xwe_audio
    xwevk xwe_moltenvk xwe_webgpu xwe_managed_runtime
    xwe_lua54 xwe_lua_mission xwe_lua_mission_sdk
)

add_custom_target(xwe_engine_sdk)
add_custom_target(xwe_engine_sdk_all)
add_custom_target(xwe_sdk_build
    COMMENT "Build all available static XWe Engine SDK archives"
)
add_custom_target(xwe_sdk_package
    COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_BINARY_DIR}" --config "$<CONFIG>"
    DEPENDS xwe_engine_sdk
    COMMENT "Install/package XWe Engine SDK headers and libraries"
    VERBATIM
)

foreach(_xwe_sdk_target IN LISTS XWE_ENGINE_SDK_TARGETS)
    if(TARGET ${_xwe_sdk_target})
        get_target_property(_xwe_type ${_xwe_sdk_target} TYPE)
        if(_xwe_type STREQUAL "STATIC_LIBRARY")
            add_dependencies(xwe_engine_sdk ${_xwe_sdk_target})
            add_dependencies(xwe_engine_sdk_all ${_xwe_sdk_target})
            add_dependencies(xwe_sdk_build ${_xwe_sdk_target})
            list(APPEND _XWE_SDK_INSTALL_TARGETS ${_xwe_sdk_target})
        elseif(_xwe_type STREQUAL "SHARED_LIBRARY")
            message(STATUS "XWe SDK: ${_xwe_sdk_target} is shared; use -DXWE_BUILD_STATIC_ENGINE=ON for archive output")
        endif()
    endif()
endforeach()

# Stable archive layout: build/lib/<Config> on multi-config generators,
# build/lib on single-config generators. MSVC produces .lib; Unix toolchains .a.
foreach(_xwe_target IN LISTS _XWE_SDK_INSTALL_TARGETS)
    set_target_properties(${_xwe_target} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
    foreach(_cfg IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
        string(TOUPPER "${_cfg}" _cfg_upper)
        set_target_properties(${_xwe_target} PROPERTIES
            ARCHIVE_OUTPUT_DIRECTORY_${_cfg_upper} "${CMAKE_BINARY_DIR}/lib/${_cfg}")
    endforeach()
endforeach()

if(XWE_SDK_INSTALL AND _XWE_SDK_INSTALL_TARGETS)
    install(TARGETS ${_XWE_SDK_INSTALL_TARGETS}
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib
        RUNTIME DESTINATION bin)
    install(DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/../Include/XWe"
        DESTINATION include)
    # Mission scripting public headers and the upstream Lua C headers are part
    # of the static SDK contract when Lua 5.4 support is enabled.
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/XWe/Scripting/"
        DESTINATION include/XWe/Scripting
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
    if(XWE_ENABLE_LUA54)
        install(FILES
            "${_XWE_LUA54_SRC}/lua.h"
            "${_XWE_LUA54_SRC}/lauxlib.h"
            "${_XWE_LUA54_SRC}/lualib.h"
            "${_XWE_LUA54_SRC}/luaconf.h"
            DESTINATION include)
        install(FILES "${xwe_lua54_upstream_SOURCE_DIR}/COPYRIGHT"
            DESTINATION share/licenses/xwe-lua54)
    endif()
    install(FILES
        "${CMAKE_CURRENT_LIST_FILE}"
        DESTINATION lib/cmake/XWeEngineSDK)
endif()

message(STATUS "XWe Engine SDK archive targets: ${_XWE_SDK_INSTALL_TARGETS}")
message(STATUS "SDK targets: xwe_sdk_build (compile archives), xwe_sdk_package (install SDK)")
