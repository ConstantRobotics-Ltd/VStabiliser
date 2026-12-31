cmake_minimum_required(VERSION 3.13)



################################################################################
## EXECUTABLE-PROJECT
## name and version
################################################################################
project(VStabiliserFuzz LANGUAGES CXX)



################################################################################
## SETTINGS
## basic project settings before use
################################################################################
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Standard C++ only (no compiler extensions)
set(CMAKE_CXX_EXTENSIONS OFF)
# Position independent code: the executable can be loaded at a random address
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
# creating output directory architecture in accordance with GNU guidelines
set(BINARY_DIR "${CMAKE_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${BINARY_DIR}/lib")
# The fuzz targets need the fuzzing engine of Clang (libFuzzer)
if(MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "${PROJECT_NAME}: the fuzz targets need Clang on Linux")
endif()



################################################################################
## TARGETS
## one executable file per entry point of untrusted data: Fuzz<Entry>.cpp
################################################################################
# Fuzzing engine, address sanitizer and undefined behavior sanitizer. The
# library is instrumented by the flags of the build:
# -DCMAKE_CXX_FLAGS="-fsanitize=fuzzer-no-link,address,undefined ..."
set(FUZZ_FLAGS -fsanitize=fuzzer,address,undefined
    -fno-sanitize-recover=all)

include(CheckCXXCompilerFlag)
include(CMakePushCheckState)
foreach(FUZZ_ENTRY Decode DecodeCommand)
    set(FUZZ_TARGET VStabiliserFuzz${FUZZ_ENTRY})
    if (NOT TARGET ${FUZZ_TARGET})
        add_executable(${FUZZ_TARGET}
            ${CMAKE_CURRENT_SOURCE_DIR}/Fuzz${FUZZ_ENTRY}.cpp)
    endif()
    target_link_libraries(${FUZZ_TARGET} VStabiliser)
    target_compile_options(${FUZZ_TARGET} PRIVATE ${FUZZ_FLAGS}
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
        -Wold-style-cast -Wcast-qual -Wformat=2 -Wnon-virtual-dtor
        -Woverloaded-virtual -Wdouble-promotion -Wimplicit-fallthrough
        -Wmissing-declarations -Wundef -Wextra-semi
        -Wzero-as-null-pointer-constant -Wdocumentation)
    target_link_options(${FUZZ_TARGET} PRIVATE ${FUZZ_FLAGS})
    # Stack protector and hardened libc calls (optimized builds only)
    target_compile_options(${FUZZ_TARGET} PRIVATE -fstack-protector-strong
        "$<$<NOT:$<CONFIG:Debug>>:-U_FORTIFY_SOURCE;-D_FORTIFY_SOURCE=2>")
    # Stack clash protection and control flow protection (x86 CET or ARM
    # pointer authentication and branch target identification), if the
    # compiler supports them for the target
    set(HARDENING_FLAGS -fstack-clash-protection -fcf-protection=full)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^([Aa][Aa][Rr][Cc][Hh]64|[Aa][Rr][Mm])")
        # The option exists only for ARM processors
        list(APPEND HARDENING_FLAGS -mbranch-protection=standard)
    endif()
    # The check uses -Werror: a flag which the compiler accepts but does not
    # use for the target (a warning on every use) is left out. The results
    # are cached under names of this library: other projects check the same
    # flags without -Werror.
    foreach(FLAG ${HARDENING_FLAGS})
        string(MAKE_C_IDENTIFIER "VSTABILISER_HAS${FLAG}" FLAG_VAR)
        cmake_push_check_state()
        set(CMAKE_REQUIRED_FLAGS -Werror)
        check_cxx_compiler_flag(${FLAG} ${FLAG_VAR})
        cmake_pop_check_state()
        if(${FLAG_VAR})
            target_compile_options(${FUZZ_TARGET} PRIVATE ${FLAG})
        endif()
    endforeach()
    # Position independent executable, full RELRO and non-executable stack
    target_link_options(${FUZZ_TARGET} PRIVATE -pie
        -Wl,-z,relro,-z,now,-z,noexecstack)
endforeach()
