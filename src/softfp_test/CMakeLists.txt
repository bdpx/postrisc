project(softfp_test)

add_executable(${PROJECT_NAME}
    ../boost_test_main.cpp
    HardFPU.cpp
    HardFPU.hpp

    Sequencer.cpp
    Sequencer.hpp

    Controller.cpp
    Controller.hpp

    test_binary.cpp
    test_unary.cpp
    test_compare.cpp
    test_cvt_i_f.cpp
    test_cvt_f_i.cpp
    test_fma.cpp

    ValuePrinter.cpp
    ValuePrinter.hpp
)

target_include_directories( ${PROJECT_NAME}
    PRIVATE ${PROJECT_SOURCE_DIR}
)

target_link_libraries(${PROJECT_NAME}
    util
)

target_link_libraries(${PROJECT_NAME}
    ${Boost_UNIT_TEST_FRAMEWORK_LIBRARY}
    ${FLOAT128_LIBRARIES}
)

#add_test(
#    NAME ${PROJECT_NAME}
#    COMMAND ${PROJECT_NAME}
#)

target_precompile_headers(${PROJECT_NAME} REUSE_FROM pch_target)
