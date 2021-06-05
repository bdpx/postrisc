project(emulator)

add_library(${PROJECT_NAME} OBJECT
    AddressSpace.hpp

    BreakpointRegister.hpp

    Configuration.cpp
    Configuration.hpp

    Core.cpp
    Core.hpp

    CoreAtomic.cpp
    CoreBase.cpp
    CoreEmulator.cpp
    CoreFpu.cpp
    CoreSystem.cpp
    CoreVector.cpp

    Debugger.cpp
    Debugger.hpp

    Device.cpp
    Device.hpp

    CpuIdentification.hpp

    DumpFormatter.hpp
    DumpFormatter.cpp

    FaultCause.hpp
    FixedCounter.hpp
    GeneralRegister.hpp

    InstructionCache.hpp

    InstructionStatisticCollector.cpp
    InstructionStatisticCollector.hpp

    ManagedAddressSpace.hpp
    PageTableCtrl.hpp
    PageTableEntry.hpp
    ProcessorStatusRegister.hpp
    ProgrammableInterruptController.hpp
    RandomUnit.hpp
    RegisterStackControlRegister.hpp
    Result.hpp
    SoftExceptionState.hpp
    TranslationCache.hpp
    TranslationHelpers.hpp
    Utils.hpp
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
#    $<$<CONFIG:DEBUG>:DEBUG_LINK_INFO_STACK>
#    $<$<CONFIG:DEBUG>:DEBUG_BACKSTORE_STACK>
)

target_include_directories(${PROJECT_NAME}
    PRIVATE ${PROJECT_SOURCE_DIR}
)

target_link_libraries(${PROJECT_NAME}
    arch
    disassembler
    util
)

target_link_libraries(${PROJECT_NAME}
    ${ATOMIC_LIBRARY}
    pthread
    ${Boost_SERIALIZATION_LIBRARY}
)

target_precompile_headers(${PROJECT_NAME} REUSE_FROM pch_target)
