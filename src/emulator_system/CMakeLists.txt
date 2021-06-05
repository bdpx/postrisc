project(emulator_system)

add_library(${PROJECT_NAME} OBJECT
    DeviceArray.cpp
    DeviceArray.hpp
    DeviceMemory.cpp
    DeviceMemory.hpp
    DeviceRom.cpp
    DeviceRom.hpp
    DeviceVideo.cpp
    DeviceVideo.hpp
    PhysMemoryMapping.cpp
    PhysMemoryMapping.hpp
    TargetSystem.cpp
    TargetSystem.hpp
)

target_include_directories(${PROJECT_NAME}
    PRIVATE ${PROJECT_SOURCE_DIR}
)

target_link_libraries(${PROJECT_NAME}
    pch_target
    arch
    disassembler
    emulator
    util
)

target_link_libraries(${PROJECT_NAME}
    ${ATOMIC_LIBRARY}
    pthread
    ${Boost_SERIALIZATION_LIBRARY}
)

target_precompile_headers(${PROJECT_NAME} REUSE_FROM pch_target)
