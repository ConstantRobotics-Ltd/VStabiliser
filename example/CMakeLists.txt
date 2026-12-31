cmake_minimum_required(VERSION 3.13)



################################################################################
## LIBRARY-PROJECT
## name and version
################################################################################
project(CustomVStabiliser VERSION 1.0.1 LANGUAGES CXX)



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
# generating the version header file from its template
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME}Version.h.in
               ${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME}Version.h)



################################################################################
## TARGETS
## create targets and add include path
################################################################################
# Library with the example of an implementation of the interface
if (NOT TARGET ${PROJECT_NAME})
    add_library(${PROJECT_NAME} STATIC
        ${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME}.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME}.h
        ${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME}Version.h)
endif()
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Program which uses the library
if (NOT TARGET VStabiliserExample)
    add_executable(VStabiliserExample ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)
endif()



################################################################################
## LINK LIBRARIES
## linking all dependencies
################################################################################
target_link_libraries(${PROJECT_NAME} VStabiliser)
target_link_libraries(VStabiliserExample ${PROJECT_NAME})

include(CheckCXXCompilerFlag)
include(CMakePushCheckState)
# Both targets have the same warnings and the same hardening
foreach(EXAMPLE_TARGET ${PROJECT_NAME} VStabiliserExample)
    if(MSVC)
        # The warning level of the targets is /W4. The flags of the project can
        # hold another level (a project which requires a CMake version below 3.15
        # gets /W3), and two levels in one command give the warning D9025. The
        # other level is removed from the flags in the scope of this folder only.
        string(REGEX REPLACE "(^| )[/-]W[0-4]( |$)" " " CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
        # All warnings, standard conformance, security checks, stack cookies and
        # control flow guard
        target_compile_options(${EXAMPLE_TARGET} PRIVATE /W4 /permissive- /sdl /GS /guard:cf)
        # ASLR, DEP and control flow guard for an executable
        target_link_options(${EXAMPLE_TARGET} PRIVATE /DYNAMICBASE /NXCOMPAT /guard:cf)
    else()
        target_compile_options(${EXAMPLE_TARGET} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
            -Wold-style-cast -Wcast-qual -Wformat=2 -Wnon-virtual-dtor
            -Woverloaded-virtual -Wdouble-promotion -Wimplicit-fallthrough
            -Wmissing-declarations -Wundef -Wextra-semi
            -Wzero-as-null-pointer-constant)
        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            target_compile_options(${EXAMPLE_TARGET} PRIVATE -Wdocumentation)
        endif()
        if(NOT WIN32)
            # Stack protector and hardened libc calls (optimized builds only)
            target_compile_options(${EXAMPLE_TARGET} PRIVATE -fstack-protector-strong
                "$<$<NOT:$<CONFIG:Debug>>:-U_FORTIFY_SOURCE;-D_FORTIFY_SOURCE=2>")
            # Stack clash protection and control flow protection (x86 CET or ARM
            # pointer authentication and branch target identification), if the
            # compiler supports them for the target
            set(HARDENING_FLAGS -fstack-clash-protection -fcf-protection=full)
            if(CMAKE_SYSTEM_PROCESSOR MATCHES "^([Aa][Aa][Rr][Cc][Hh]64|[Aa][Rr][Mm])")
                # The option exists only for ARM processors
                list(APPEND HARDENING_FLAGS -mbranch-protection=standard)
            endif()
            # The check uses -Werror: a flag which the compiler accepts but does
            # not use for the target (a warning on every use, for example Clang 15
            # and -fstack-clash-protection on AArch64) is left out. The results
            # are cached under names of this library: other projects check the
            # same flags without -Werror.
            foreach(FLAG ${HARDENING_FLAGS})
                string(MAKE_C_IDENTIFIER "VSTABILISER_HAS${FLAG}" FLAG_VAR)
                cmake_push_check_state()
                set(CMAKE_REQUIRED_FLAGS -Werror)
                check_cxx_compiler_flag(${FLAG} ${FLAG_VAR})
                cmake_pop_check_state()
                if(${FLAG_VAR})
                    target_compile_options(${EXAMPLE_TARGET} PRIVATE ${FLAG})
                endif()
            endforeach()
        endif()
        if(UNIX AND NOT APPLE)
            # Position independent executable, full RELRO and non-executable stack
            target_link_options(${EXAMPLE_TARGET} PRIVATE -pie
                -Wl,-z,relro,-z,now,-z,noexecstack)
        endif()
    endif()
endforeach()
