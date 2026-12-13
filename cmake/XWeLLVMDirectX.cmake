# Optional LLVM DirectX backend discovery.
# Official prebuilt LLVM Windows distributions may not contain the experimental
# DirectX target; use a custom LLVM build with LLVM_EXPERIMENTAL_TARGETS_TO_BUILD=DirectX.
if(NOT DEFINED XWE_LLVM_ROOT OR XWE_LLVM_ROOT STREQUAL "")
    set(XWE_LLVM_ROOT "C:/Program Files/LLVM" CACHE PATH "LLVM installation root")
endif()

set(XWE_LLVM_LLC_EXECUTABLE "" CACHE FILEPATH "Path to LLVM llc.exe")
if(NOT XWE_LLVM_LLC_EXECUTABLE)
    find_program(XWE_LLVM_LLC_EXECUTABLE
        NAMES llc.exe llc
        HINTS "${XWE_LLVM_ROOT}/bin"
        NO_DEFAULT_PATH)
endif()

set(XWE_LLVM_CLANG_EXECUTABLE "" CACHE FILEPATH "Path to LLVM clang.exe")
if(NOT XWE_LLVM_CLANG_EXECUTABLE)
    find_program(XWE_LLVM_CLANG_EXECUTABLE
        NAMES clang.exe clang
        HINTS "${XWE_LLVM_ROOT}/bin"
        NO_DEFAULT_PATH)
endif()

if(NOT XWE_LLVM_LLC_EXECUTABLE)
    message(FATAL_ERROR
        "XWE_ENABLE_LLVM_DXIL=ON but llc was not found under '${XWE_LLVM_ROOT}/bin'. "
        "Install/build LLVM with llc or set XWE_LLVM_LLC_EXECUTABLE.")
endif()

execute_process(COMMAND "${XWE_LLVM_LLC_EXECUTABLE}" --version
    OUTPUT_VARIABLE _XWE_LLVM_LLC_VERSION
    ERROR_VARIABLE _XWE_LLVM_LLC_VERSION_ERR
    RESULT_VARIABLE _XWE_LLVM_LLC_VERSION_RESULT)
if(NOT _XWE_LLVM_LLC_VERSION_RESULT EQUAL 0)
    message(FATAL_ERROR "Unable to execute LLVM llc: ${_XWE_LLVM_LLC_VERSION_ERR}")
endif()
message(STATUS "XWe LLVM llc: ${XWE_LLVM_LLC_EXECUTABLE}")
message(STATUS "XWe LLVM version: ${_XWE_LLVM_LLC_VERSION}")

# Use this helper for frontend-produced LLVM IR. DXIL target triple encodes
# shader model and stage, e.g. dxil-pc-shadermodel6.6-pixel.
function(xwe_compile_llvm_dxil input_ir output_file shader_model stage)
    if(NOT shader_model MATCHES "^[0-9]+\\.[0-9]+$")
        message(FATAL_ERROR "shader_model must look like 6.6 (received '${shader_model}')")
    endif()
    set(_valid_stages pixel vertex geometry hull domain compute library
        raygeneration intersection anyhit closesthit miss callable mesh amplification)
    if(NOT stage IN_LIST _valid_stages)
        message(FATAL_ERROR "Unsupported LLVM DXIL stage '${stage}'")
    endif()
    get_filename_component(_output_dir "${output_file}" DIRECTORY)
    if(_output_dir)
        file(MAKE_DIRECTORY "${_output_dir}")
    endif()
    add_custom_command(
        OUTPUT "${output_file}"
        COMMAND "${XWE_LLVM_LLC_EXECUTABLE}"
            "-mtriple=dxil-pc-shadermodel${shader_model}-${stage}"
            -filetype=obj -o "${output_file}" "${input_ir}"
        DEPENDS "${input_ir}"
        COMMENT "LLVM DXIL SM${shader_model} ${stage}: ${input_ir}"
        VERBATIM)
endfunction()

# This target confirms toolchain discovery. Actual shader outputs are registered
# by consumers through xwe_compile_llvm_dxil().
add_custom_target(xwe_llvm_dxil_toolchain
    COMMAND "${XWE_LLVM_LLC_EXECUTABLE}" --version
    COMMENT "LLVM DirectX backend toolchain (target availability is validated at compile time)"
    VERBATIM)
