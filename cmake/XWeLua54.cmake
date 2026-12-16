include(FetchContent)

if(NOT CMAKE_C_COMPILER_LOADED)
    enable_language(C)
endif()

# Lua 5.4.8 upstream source archive. Build as a static C library so consumers
# receive the complete Lua C ABI without a runtime lua54.dll dependency.
FetchContent_Declare(xwe_lua54_upstream
    URL https://www.lua.org/ftp/lua-5.4.8.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_GetProperties(xwe_lua54_upstream)
if(NOT xwe_lua54_upstream_POPULATED)
    FetchContent_Populate(xwe_lua54_upstream)
endif()
set(_XWE_LUA54_SRC ${xwe_lua54_upstream_SOURCE_DIR}/src)

add_library(xwe_lua54 STATIC
    ${_XWE_LUA54_SRC}/lapi.c ${_XWE_LUA54_SRC}/lcode.c
    ${_XWE_LUA54_SRC}/lctype.c ${_XWE_LUA54_SRC}/ldebug.c
    ${_XWE_LUA54_SRC}/ldo.c ${_XWE_LUA54_SRC}/ldump.c
    ${_XWE_LUA54_SRC}/lfunc.c ${_XWE_LUA54_SRC}/lgc.c
    ${_XWE_LUA54_SRC}/llex.c ${_XWE_LUA54_SRC}/lmem.c
    ${_XWE_LUA54_SRC}/lobject.c ${_XWE_LUA54_SRC}/lopcodes.c
    ${_XWE_LUA54_SRC}/lparser.c ${_XWE_LUA54_SRC}/lstate.c
    ${_XWE_LUA54_SRC}/lstring.c ${_XWE_LUA54_SRC}/ltable.c
    ${_XWE_LUA54_SRC}/ltm.c ${_XWE_LUA54_SRC}/lundump.c
    ${_XWE_LUA54_SRC}/lvm.c ${_XWE_LUA54_SRC}/lzio.c
    ${_XWE_LUA54_SRC}/lauxlib.c ${_XWE_LUA54_SRC}/lbaselib.c
    ${_XWE_LUA54_SRC}/lcorolib.c ${_XWE_LUA54_SRC}/ldblib.c
    ${_XWE_LUA54_SRC}/liolib.c ${_XWE_LUA54_SRC}/lmathlib.c
    ${_XWE_LUA54_SRC}/loadlib.c ${_XWE_LUA54_SRC}/loslib.c
    ${_XWE_LUA54_SRC}/lstrlib.c ${_XWE_LUA54_SRC}/ltablib.c
    ${_XWE_LUA54_SRC}/lutf8lib.c ${_XWE_LUA54_SRC}/linit.c)
target_include_directories(xwe_lua54 PUBLIC ${_XWE_LUA54_SRC})
target_compile_features(xwe_lua54 PRIVATE c_std_99)
set_target_properties(xwe_lua54 PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)
set_target_properties(xwe_lua54 PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Mission convenience host: full Lua API remains available to C++ consumers;
# this helper creates a state with selected safe standard libraries only.
add_library(xwe_lua_mission STATIC src/scripting/LuaMissionABI.cpp)
target_include_directories(xwe_lua_mission PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include ${_XWE_LUA54_SRC})
target_compile_features(xwe_lua_mission PUBLIC cxx_std_20)
target_link_libraries(xwe_lua_mission PUBLIC xwe_lua54)
message(STATUS "XWe: upstream Lua 5.4.8 full C ABI enabled (static)")

# C++ convenience SDK archive. On MSVC this produces xwe_lua_mission_sdk.lib;
# on ELF platforms it produces libxwe_lua_mission_sdk.a.
add_library(xwe_lua_mission_sdk STATIC src/scripting/LuaMissionSDK.cpp)
target_include_directories(xwe_lua_mission_sdk PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include ${_XWE_LUA54_SRC})
target_compile_features(xwe_lua_mission_sdk PUBLIC cxx_std_20)
target_link_libraries(xwe_lua_mission_sdk PUBLIC xwe_lua_mission)
set_target_properties(xwe_lua_mission_sdk PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
    ARCHIVE_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/lib/Debug
    ARCHIVE_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/lib/Release
    ARCHIVE_OUTPUT_DIRECTORY_RELWITHDEBINFO ${CMAKE_BINARY_DIR}/lib/RelWithDebInfo
    ARCHIVE_OUTPUT_DIRECTORY_MINSIZEREL ${CMAKE_BINARY_DIR}/lib/MinSizeRel)
