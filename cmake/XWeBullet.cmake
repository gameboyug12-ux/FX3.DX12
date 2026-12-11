# Optional Bullet 3 rigid-body backend for XWe gameplay.
option(XWE_ENABLE_BULLET "Fetch and build Bullet Physics 3 for XWe" OFF)
if(XWE_BUILD_ENGINE AND XWE_ENABLE_BULLET)
    include(FetchContent)
    set(BUILD_BULLET2_DEMOS OFF CACHE BOOL "" FORCE)
if(MSVC)
    set(USE_MSVC_RUNTIME_LIBRARY_DLL ON CACHE BOOL "Use the same dynamic CRT as XWe" FORCE)
endif()
    set(BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
    set(BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
    set(BUILD_CPU_DEMOS OFF CACHE BOOL "" FORCE)
    set(BUILD_OPENGL3_DEMOS OFF CACHE BOOL "" FORCE)
    set(BUILD_BULLET3 OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(bullet3
        GIT_REPOSITORY https://github.com/bulletphysics/bullet3.git
        GIT_TAG 3.25
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(bullet3)

    add_library(xwe_physics_bullet STATIC src/physics/bullet/BulletPhysicsWorld.cpp)
    target_include_directories(xwe_physics_bullet
        PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
        PRIVATE "${bullet3_SOURCE_DIR}/src")
    target_compile_definitions(xwe_physics_bullet PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_features(xwe_physics_bullet PUBLIC cxx_std_20)
    target_link_libraries(xwe_physics_bullet PUBLIC BulletDynamics BulletCollision LinearMath)
    if(MSVC)
        target_compile_options(xwe_physics_bullet PRIVATE /W4 /permissive- /Zc:__cplusplus)
    endif()
    message(STATUS "XWe Bullet Physics 3 backend enabled")
endif()
