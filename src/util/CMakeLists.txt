project(util)

add_library( ${PROJECT_NAME} OBJECT
    aes.cpp
    aes.hpp
    common.hpp
    crc32.hpp
    endianness.hpp
    fmt.cpp
    fmt.hpp
    getch.cpp
    logger.cpp
    logger.hpp
    quadruple.cpp
    quadruple.hpp
    setup.cpp
    SortedNameTable.hpp
)

target_include_directories( ${PROJECT_NAME}
    PRIVATE ${PROJECT_SOURCE_DIR}
)

target_link_libraries(${PROJECT_NAME}
    ${CMAKE_DL_LIBS}
    ${FLOAT128_LIBRARIES}
    ${Backtrace_LIBRARY}
    backtrace
)

target_precompile_headers(${PROJECT_NAME} REUSE_FROM pch_target)
