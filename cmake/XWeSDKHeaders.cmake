# Public, source-independent SDK headers and datatype companion package.
# No engine implementation sources are compiled by this helper.
add_library(xwe_sdk_headers INTERFACE)
target_include_directories(xwe_sdk_headers INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(xwe_sdk_headers INTERFACE cxx_std_20)
add_library(XWe::SDKHeaders ALIAS xwe_sdk_headers)

if(XWE_SDK_INSTALL)
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/XWe"
        DESTINATION include
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp" PATTERN "*.hxx")
    install(TARGETS xwe_sdk_headers EXPORT XWeSDKHeadersTargets)
    install(EXPORT XWeSDKHeadersTargets
        NAMESPACE XWe::
        DESTINATION lib/cmake/XWeSDKHeaders)
endif()

message(STATUS "XWe: source-independent public SDK headers target XWe::SDKHeaders available")
