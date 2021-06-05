#pragma once

#include "disassembler/Decoder.hpp"
#include "assembler/Assembler.hpp"
#include "emulator/AddressSpace.hpp" // for PhysAddress

namespace postrisc {

#define DECLARE_COMMAND_LINE_PARAMETERS_TABLE(X) \
    X("assemble",            0, "",                    assemble,             "assemble to binary: <file.s >file.bin") \
    X("assemble-c",          0, "",                    assemble_c,           "assemble to embeddable C/C++ array") \
    X("base-address",        1, "=VA",                 base_address,         "set base virtual address for loaded image") \
    X("device-array",        3, "=PA;VA;size",         device_array,         "set device-array info: physical address PA, virtual address VA, config-size") \
    X("disasm",              0, "",                    disasm,               "disassemble binary file (*.bin): <file.bin >file.s") \
    X("disasm-bin",          0, "",                    disasm_bin,           "disassemble and dump binary: <file.bin >file.s") \
    X("dump-file",           1, "=filepath",           dump_file,            "dump final state to file") \
    X("env",                 1, "=key=value",          env,                  "add guest app environment variable") \
    X("exeapp",              0, "",                    exeapp,               "execute app binary in emulator: file.bin >result.txt") \
    X("execute",             1, "=filepath",           execute,              "execute binary in emulator: file.bin >result.txt") \
    X("export-definitions",  0, "",                    export_definitions,   "export asm known predefined constants") \
    X("export-log-options",  0, "",                    export_log_options,   "export logging options") \
    X("generate-html",       0, "",                    generate_html,        "generate html ISA manual") \
    X("generate-llvm",       0, "",                    generate_llvm,        "generate LLVM encoding tablegen file") \
    X("generate-codegen",    1, "=path/to/dir",        generate_codegen,     "generate LLVM-LIT codegen tests") \
    X("gui",                 0, "",                    gui,                  "start as a GUI app (Qt).") \
    X("help",                0, "",                    help,                 "display this information.") \
    X("instruction-limit",   1, "=value",              instruction_limit,    "set instruction limit (number)") \
    X("log-file",            1, "=filepath",           log_file,             "set log file path") \
    X("log-level",           1, "=value",              log_level,            "set logging level") \
    X("log-subsystem",       1, "=mask",               log_subsystem,        "set logging subsystems mask") \
    X("memory",              2, "=size;PA",            memory,               "add memory device: size, physical address PA") \
    X("num-cores",           1, "=value",              num_cores,            "set number of cores (1-4)") \
    X("paging",              2, "=nbits;nlevels",      paging,               "set paging info: page_offset (12-16 bits), number of levels (1-4)") \
    X("pa-size",             1, "=nbits",              pa_size,              "set physical address size in bits (40-60)") \
    X("param",               1, "=anytext",            param,                "add guest app parameter") \
    X("profiling",           0, "",                    profiling,            "do profiling (per bundle)") \
    X("rom",                 3, "=filepath;PA;VA",     rom,                  "add ROM image: file path, physical address PA, virtual address VA") \
    X("scan",                0, "",                    scan,                 "scan and tokenize source: <file.s >file.txt") \
    X("scan-html",           0, "",                    scan_html,            "scan and html-markup source: <file.s >file.html") \
    X("timing-info",         0, "",                    timing_info,          "report timing info") \
    X("verbose",             0, "",                    verbose,              "verbose") \
    X("version",             0, "",                    version,              "display this program's version information") \
    X("video",               4, "=PA;VA;width;heigth", video,                "add video device: set physical address PA, virtual address VA, width, height") \
    X("video-capture",       1, "=path/to/videofile",  video_capture,        "capture video for Doom-1 emulation") \

enum command_t {
#define COMMAND_LINE_ACTION_ENUM(PARAM, NUM, SAMPLE, NAME, DESCR) command_##NAME,
    DECLARE_COMMAND_LINE_PARAMETERS_TABLE(COMMAND_LINE_ACTION_ENUM)
#undef COMMAND_LINE_ACTION_ENUM
   command_unknown
};

class DoomInterface;

enum configuration_flags {
    CONFIG_TIMING         = 1U << 0,
    CONFIG_PROFILE        = 1U << 1,
    CONFIG_VERBOSE        = 1U << 2,
};

class MemoryConfig {
public:
    MemoryConfig(PhysAddress _address, size_t _size) : address(_address), size(_size) {}

public:
    PhysAddress  address;
    size_t        size;
};

class RomConfig {
public:
    RomConfig(void)
        : phys_address(U64C(0x00000000fc000000))
        , virt_address(U64C(0xfffffffffc000000))
    {}

public:
    PhysAddress            phys_address;
    VirtAddress            virt_address;
    std::vector<std::byte> data;
};

class VideoConfig {
public:
    VideoConfig(void)
        : phys_address(U64C(0x00000000fb000000))
        , virt_address(U64C(0xfffffffffb000000))
        , width(360)
        , height(240)
    {}

public:
    PhysAddress phys_address;
    VirtAddress virt_address;
    u32 width;
    u32 height;
};

class DeviceArrayConfig {
public:
    DeviceArrayConfig(void)
        : max_config_space_size (4 * 1024)
        , phys_address(U64C(0x00000000fee00000))
        , virt_address(U64C(0xfffffffffee00000))
    {}

public:
    u32           max_config_space_size; // default 4KiB
    PhysAddress   phys_address;
    VirtAddress   virt_address;
};

class Configuration {
public:
    Configuration(void);
    ~Configuration(void);

    bool is_gui(void) const { return m_is_gui; }

    bool parse(int argc, char **argv);
    int usage(std::ostream& out) const;
    int run(DoomInterface& doom) const;

    void SetDefaults(void);
    void ExportDefinitions(Assembler& assembler) const;
    u32 get_config_flags(void) const { return m_config_flags; }
    void add_config_flags(u32 flags) { m_config_flags |= flags; }
    u64 get_base_address(void) const { return m_base_address; }
    u64 get_instruction_limit(void) const { return m_instruction_limit; }
    u32 get_ncores(void) const { return m_ncores; }
    u32 get_bits_per_physical_address(void) const { return m_bits_per_physical_address; }
    u32 get_bits_per_page_offset(void) const { return m_bitsPerPageOffset; }
    u32 get_paging_levels(void) const { return m_numberOfPagingLevels; }
    const std::vector<MemoryConfig>& get_memory_devices(void) const { return m_memory_devices; }
    const std::vector<RomConfig>& get_rom_devices(void) const { return m_rom_devices; }
    const VideoConfig& get_video_device(void) const { return m_video_device; }
    const DeviceArrayConfig& get_device_array_config(void) const { return m_device_array_config; }
    const std::string& get_video_file_name(void) const { return m_video_file_name; }

private:
    int do_version(void) const;
    int do_tokenize(void) const;
    int do_tokenize_html(void) const;
    int do_assemble(void) const;
    int do_disassemble(disassembler_mode mode) const;
    int do_execute(void) const;
    int do_execute_app(DoomInterface& doom) const;
    int do_export_html(void) const;
    int do_export_definitions(void) const;
    int do_export_log_options(void) const;
    int do_generate_html(void) const;
    int do_generate_llvm(void) const;
    int do_generate_codegen(void) const;

    bool check(void);
    void Clear(void);

private:
    bool m_is_gui = false;
    u32 m_config_flags = 0;
    u32 m_bits_per_physical_address = 44;
    u32 m_bitsPerPageOffset = 12;    // vmem page size 2^bitsPerPageOffset
    u32 m_numberOfPagingLevels = 3;  // top-down page table levels
    command_t m_command = command_unknown;
    u32 m_ncores = 1;
    u64 m_instruction_limit = std::numeric_limits<u64>::max();
    u64 m_base_address = 0;
    std::vector<MemoryConfig> m_memory_devices;
    std::vector<RomConfig> m_rom_devices;
    VideoConfig m_video_device;
    DeviceArrayConfig m_device_array_config;
    std::string m_dump_file_name;
    std::string m_file_name;
    std::string m_video_file_name;
    std::map<std::string, std::string> m_env;
    std::vector<std::string> m_param;
    std::future<int> m_Task;
    Assembler::assemble_mode m_assemble_mode = Assembler::assemble_mode_obj;
};

} // namespace postrisc
