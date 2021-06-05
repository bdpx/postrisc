project(disassembler)

add_library( ${PROJECT_NAME} OBJECT
    Decoder.cpp
    Decoder.hpp
    ExeFileHeader.cpp
    ExeFileHeader.hpp
    LabelMarker.cpp
    LabelMarker.hpp
)

target_include_directories( ${PROJECT_NAME}
    PRIVATE ${PROJECT_SOURCE_DIR}
)

target_precompile_headers(${PROJECT_NAME} REUSE_FROM pch_target)
