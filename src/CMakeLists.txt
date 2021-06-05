project(src)

include_directories(AFTER ${CMAKE_CURRENT_SOURCE_DIR})

if("${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}" STREQUAL "x86_64")
    message(STATUS "Use x86_64 fpu options")
    add_compile_options(
        -mfpmath=sse
        -msse2
        -mfma
        -fexcess-precision=16
        #-march=native
        #-mavx512f
        #-mavx512fp16
    )
endif()

add_compile_options(
    $<$<CXX_COMPILER_ID:Clang>:-ffp-model=strict>
    $<$<CXX_COMPILER_ID:GNU>:-frounding-math>
    $<$<CXX_COMPILER_ID:GNU>:-fsignaling-nans>
    $<$<CXX_COMPILER_ID:GNU>:-fno-fast-math>
)

#precompiled headers
if(WIN32)
    add_compile_definitions(
        _WIN32_WINNT=0x0A00 # Windows 10/11
        WINVER=0x0A00 # Windows 10/11
        UNICODE
        _UNICODE
    )
endif()

add_library(pch_target OBJECT
    pch.cpp
)
target_precompile_headers(pch_target PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/pch.hpp"
)

add_subdirectory(arch)
add_subdirectory(assembler)
add_subdirectory(disassembler)
add_subdirectory(emulator)
add_subdirectory(emulator_app)
add_subdirectory(emulator_system)
add_subdirectory(llvm_codegen)
add_subdirectory(util)
add_subdirectory(postrisc)
add_subdirectory(webserver)
add_subdirectory(http)

add_subdirectory(assembler_test)
add_subdirectory(emulator_test)
add_subdirectory(util_test)
add_subdirectory(softfp_test)
add_subdirectory(softfp_timing)

# DOXYGEN support

if (CMAKE_BUILD_TYPE MATCHES "^[Rr]eleaseX")
    # first we can indicate the documentation build as an option and set it to ON by default
    option(BUILD_DOC "Build documentation" ON)

    # check if Doxygen is installed
    find_package(Doxygen)
    if (DOXYGEN_FOUND)
        # set input and output files
        set(DOXYGEN_IN ${CMAKE_CURRENT_SOURCE_DIR}/../docs/Doxyfile.in)
        set(DOXYGEN_OUT ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile)

        # request to configure the file
        configure_file(${DOXYGEN_IN} ${DOXYGEN_OUT} @ONLY)
        message("Doxygen build started")

        # note the option ALL which allows to build the docs together with the application
        add_custom_target( doc_doxygen ALL
            COMMAND ${DOXYGEN_EXECUTABLE} ${DOXYGEN_OUT}
            WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
            COMMENT "Generating API documentation with Doxygen"
        VERBATIM )
    else (DOXYGEN_FOUND)
        message("Doxygen need to be installed to generate the doxygen documentation")
    endif (DOXYGEN_FOUND)
endif()

# CPPCHECK support
# cmake --build . --target cppcheck

find_program(CPPCHECK_EXECUTABLE NAMES cppcheck)
if(CPPCHECK_EXECUTABLE)
    add_custom_target(cppcheck
        COMMAND ${CPPCHECK_EXECUTABLE}
            --project=${CMAKE_BINARY_DIR}/compile_commands.json
            --enable=all #warning,style,performance,portability
            --inline-suppr
            --quiet
            # --suppress=missingIncludeSystem
            --suppress=preprocessorErrorDirective
            --inconclusive
            --include="pch.hpp"
            # Exclude build directory and third-party libraries
            -I /usr/include/c++/16
            -i ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Running cppcheck on compile_commands.json..."
        USES_TERMINAL
    )
endif()

# cmake -S ../postrisc -B . -DENABLE_CLANG_TIDY=ON
# cmake --build . -- -j24
# run-clang-tidy -p .

if(ENABLE_CLANG_TIDY)
    find_program(CLANG_TIDY_EXE NAMES "clang-tidy" REQUIRED)
    set(CMAKE_CXX_CLANG_TIDY "${CLANG_TIDY_EXE} -checks=-*,readability-*")
endif()
