#pragma once

#include "doom/DoomInterface.hpp"
#include "emulator/Configuration.hpp"
#include "emulator/ManagedAddressSpace.hpp"
#include "emulator/Core.hpp"
#include "ElfLoader.hpp"

#define SYS_dump_value           1973
#define SYS_dump_memory          1974
#define SYS_doom_init            2001
#define SYS_doom_drawFrame       2002
#define SYS_doom_sleepMs         2003
#define SYS_doom_getTicksMs      2004
#define SYS_doom_getKey          2005
#define SYS_doom_setWindowTitle  2006

namespace postrisc {

template<typename T>
using
memory_aligned_vector = std::vector<T, boost::alignment::aligned_allocator<T, 64 * 1024>>;

template<size_t N>
class HostAccessBlock {
public:
    using vm_t = util::default_initializer<u32, 0>;
public:
    std::array<vm_t, N> data;
};

class TargetSingleApp final : public ManagedAddressSpace<TargetSingleApp> {
public:
    explicit TargetSingleApp(DoomInterface& doom);
    explicit TargetSingleApp(size_t pagesize, DoomInterface& doom);
    ~TargetSingleApp(void) override;

    Result phys_read(const PhysAddress address, u8& value) const override { return phys_read_type(address, value); }
    Result phys_read(const PhysAddress address, u16& value) const override { return phys_read_type(address, value); }
    Result phys_read(const PhysAddress address, u32& value) const override { return phys_read_type(address, value); }
    Result phys_read(const PhysAddress address, u64& value) const override { return phys_read_type(address, value); }
    Result phys_read(const PhysAddress address, u128& value) const override { return phys_read_type(address, value); }

    Result phys_read(const PhysAddress pa, size_t len, void *bytes) const override {
        //LOG_DEBUG(LOG_PLATFORM) << "address=" << pa << " len=" << len;
        memcpy(bytes, to_host<const u8>(pa), len);
        return Result::ok();
    }

    Result phys_write(const PhysAddress address, u8 value) override { return phys_write_type(address, value); }
    Result phys_write(const PhysAddress address, u16 value) override { return phys_write_type(address, value); }
    Result phys_write(const PhysAddress address, u32 value) override { return phys_write_type(address, value); }
    Result phys_write(const PhysAddress address, u64 value) override { return phys_write_type(address, value); }
    Result phys_write(const PhysAddress address, u128 value) override { return phys_write_type(address, value); }

    Result phys_write(const PhysAddress pa, size_t len, const void *bytes) override {
        //LOG_DEBUG(LOG_PLATFORM) << "address=" << pa << " len=" << len;
        memcpy(to_host<u8>(pa), bytes, len);
        return Result::ok();
    }

    Result phys_complex_operation(const PhysAddress pa, size_t UNUSED(len), MemoryOperation& op) override {
        //LOG_DEBUG(LOG_PLATFORM) << "address=" << pa << " len=" << len;
        return op.complex_operation(to_host<u8>(pa));
    }

    void dump_mapping(const DumpFormatter& out) const override;

    int DoSyscall(unsigned code, u64 &result, u64 r1, u64 r2, u64 r3, u64 r4, u64 r5, u64 r6) override;
    int AddHostMemory(const void *p, size_t size, u64 protection);
    int RemoveHostMemory(void *p, size_t size);
    int StartEmulation(const Configuration& configuration, const std::vector<std::string>& argv, const std::map<std::string, std::string>& env);
    void dump(std::ostream& out);

    template<typename helper>
    std::expected<PhysAddress, Result> TranslateAddress(Core& UNUSED(core), const VirtAddress va, u64 requested_rights, u64 unexpected_rights) const {
        LOG_DEBUG(LOG_PAGETABLE)
            << "address=" << va
            << " rights=" << fmt::hex(requested_rights);

        const u64 address = va.get_address();
        const u64 page = get_page_number(address);

        auto it = m_HostAccessMap.find(page / pages_per_block);
        assert(!m_HostAccessMap.empty());
        if (unlikely(it == m_HostAccessMap.end())) {
            report_page_fault(address);
            return std::unexpected(helper::invalid_address());
        }

        // check access
        auto const protection = it->second.data[page % pages_per_block];
        if (unlikely((protection & (requested_rights | unexpected_rights)) != requested_rights)) {
            report_access_fault(address);
            return std::unexpected(Result::general_protection);
        }
        return PhysAddress(address);
    }

private:
    // for identical guest-host memory mapping
    template<typename T> static T* to_host(const PhysAddress pa) { return reinterpret_cast<T*>(pa.get_address()); }

    static int TargetProtectionToHost(int protection);
    static u64 TargetProtectionToEmulator(int protection);

    uintptr_t PageSizeRoundDown(uintptr_t addr) const;
    uintptr_t PageSizeRoundUp(uintptr_t addr) const;

    const std::span<std::byte> virtual_alloc(size_t size);
    void virtual_free(const std::span<std::byte> data);

    int load_program(const std::span<const std::byte> original_file, ElfInfo& elf_info, std::span<std::byte>& image);
    int load_elf_module(const char *file_name, ElfInfo& elf_info, std::span<std::byte>& image);

    template<typename ELF> size_t ComputeMapSize(
        const std::span<const typename ELF::ELF_PHDR> phdr);
    template<typename ELF> int load_program(
        const std::span<const std::byte> original_file, ElfInfo& elf_info, std::span<std::byte>& image);
    template<typename ELF> int map_protect(
        const std::span<const std::byte> image, const std::span<const typename ELF::ELF_PHDR> program_headers);
    template<typename ELF> int map_image(
        const std::span<std::byte> mapped_image, const std::span<const std::byte> original_file,
        const std::span<const typename ELF::ELF_PHDR> program_headers);
    template<typename ELF> int parse_symtab(
        const std::span<const typename ELF::ELF_SHDR> shdr, const typename ELF::ELF_SHDR& section,
        const typename ELF::ELF_SHDR& str_section, const std::span<const char> shstrtab,
        const std::span<const std::byte> original_file, const std::span<const std::byte> image, Decoder& tempDecoder);
    template<typename ELF> int parse_code(
        const typename ELF::ELF_SHDR& section, const std::span<const std::byte> image, Decoder& tempDecoder);
    template<typename ELF> int parse_dynamic(
        const typename ELF::ELF_SHDR& section,
        const std::span<const std::byte> original_file, const std::span<const std::byte> image, ElfInfo& elf_info);
    template<typename ELF> int parse_rel(
        const typename ELF::ELF_SHDR& section, const std::span<const std::byte> original_file, const std::span<std::byte> image);
    template<typename ELF> int parse_rela(
        const typename ELF::ELF_SHDR& section, const std::span<const std::byte> original_file, const std::span<std::byte> image);
    template<typename ELF> u8* prepare_stack(
        const std::span<std::byte> stack, const std::vector<std::string>& argv, const std::map<std::string, std::string>& env, ElfInfo& elf_info);

    void prepare_backstore(const std::span<std::byte> data);
    void report_page_fault(u64 address) const;
    void report_access_fault(u64 address) const;

    template<typename TYPE> Result phys_read_type(const PhysAddress pa, TYPE& data) const {
        // LOG_DEBUG(LOG_PLATFORM) << "address=" << pa << ' ' << sizeof(TYPE);
        data = *to_host<const TYPE>(pa);
        return Result::ok();
    }

    template<typename TYPE> Result phys_write_type(const PhysAddress pa, TYPE data) {
        // LOG_DEBUG(LOG_PLATFORM) << "address=" << pa << ' ' << sizeof(TYPE);
        *to_host<TYPE>(pa) = data;
        return Result::ok();
    }

    u64 system_brk(u64 addr);
    u64 system_close(u64 fd);
    u64 system_clock_gettime(u64 clk_id, u64 pres);
    u64 system_exit_group(u64 status);
    u64 system_exit(u64 status);
    u64 system_ioctl(u64 fd, u64 request, u64 param1, u64 param2, u64 param3, u64 param4);
    u64 system_lseek(u64 fd, u64 offset, u64 whence);
    u64 system_mkdir(u64 pathname, u64 mode);
    u64 system_mmap(u64 addr, u64 length, u64 prot, u64 flags, u64 fd, u64 offset);
    u64 system_munmap(u64 addr, u64 length);
    u64 system_mprotect(u64 addr, u64 len, u64 prot);
    u64 system_nanosleep(u64 req, u64 rem);
    u64 system_open(u64 pathname, u64 flags, u64 mode);
    u64 system_pipe2(u64 pfildes, u64 flags);
    u64 system_read(u64 fd, u64 addr, u64 size);
    u64 system_readv(u64 fd, u64 piovec, u64 iovcnt);
    u64 system_rt_sigaction(u64 signum, u64 psigaction_act, u64 psigaction_oldact);
    u64 system_rt_sigprocmask(u64 how, u64 psigset, u64 poldsigset);
    u64 system_set_tid_address(u64 tidptr);
    u64 system_wait4(u64 pid, u64 stat_addr, u64 options, u64 rusage_addr);
    u64 system_write(u64 fd, u64 addr, u64 size);
    u64 system_writev(u64 fd, u64 piovec, u64 iovcnt);
    // debug syscalls
    u64 system_dump_value(u64 line, u64 file, u64 func, u64 value);
    u64 system_dump_memory(u64 line, u64 file, u64 func, u64 addr, u64 size);
    // doom syscalls
    u64 system_doom_init(u64 resx, u64 resy);
    u64 system_doom_drawFrame(u64 screenbuffer, u64 resx, u64 resy, u64 colormap);
    u64 system_doom_sleepMs(u64 ms);
    u64 system_doom_getTicksMs(void);
    u64 system_doom_getKey(u64 ppressed, u64 pcdoomKey);
    u64 system_doom_setWindowTitle(u64 pctitle);

private:
    bool syscall_force_fail = false;

    // group pages mapping
    static const size_t pages_per_block = 1024;
    std::map<uintptr_t, HostAccessBlock<pages_per_block>>   m_HostAccessMap;

    DoomInterface& doom_interface;
    std::chrono::steady_clock::time_point start_time;
};

} // namespace postrisc
