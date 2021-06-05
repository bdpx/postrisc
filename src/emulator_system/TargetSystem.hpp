#pragma once

#include "emulator/ManagedAddressSpace.hpp"
#include "emulator/PageTableCtrl.hpp"
#include "emulator/Device.hpp"
#include "emulator/Core.hpp"
#include "emulator/Configuration.hpp"
#include "DeviceVideo.hpp"
#include "disassembler/Decoder.hpp"
#include "PhysMemoryMapping.hpp"
#include "DeviceArray.hpp"

namespace postrisc {

#define FIND_DEVICE(pa, len)                                                   \
    const u64 address = pa.get_address();                                      \
    /* Find the device with the base address */                                \
    /* closest to but less than or equal address */                            \
    auto it = m_phys_memory_map.lower_bound(address);                          \
    /* at least null device should be presented, plus CoreArray */             \
    assert(!m_phys_memory_map.empty());                                        \
    if (unlikely(it == m_phys_memory_map.end())) {                             \
        LOG_ERROR(LOG_EXCEPTION | LOG_PLATFORM)                                \
            << "no device at : " << fmt::hex(address)                          \
            << " size=" << len;                                                \
        return Result::machine_check;                                          \
    }                                                                          \
    /* address should be after device base address */                          \
    assert(it->first <= address);                                              \
    if (unlikely(address + len > it->first + it->second.get_size())) {         \
        LOG_ERROR(LOG_EXCEPTION | LOG_PLATFORM)                                \
            << "unimplemented address: " << fmt::hex(address)                  \
            << " size=" << len                                                 \
            << " start=" << fmt::hex(it->first)                                \
            << " size=" << it->second.get_size() << std::endl;                 \
        return Result::machine_check;                                          \
    }                                                                          \
    const DeviceOffset device_offset(address - it->first);                     \
    auto& mapping = it->second;

class DeviceArray;
class ExeFileHeader;

using phys_memory_map = std::map<u64, PhysMemoryMapping, std::greater<u64>>;

class TargetSystem final : public ManagedAddressSpace<TargetSystem> {
friend class emulator_test_fixture; // security hole for unittests

public:
    TargetSystem(void);
    ~TargetSystem(void) override;

    u64 size(void) const;

    Result phys_read(const PhysAddress address, u8& value) const override { return phys_read_type(address, value); }
    Result phys_read(const PhysAddress address, u16& value) const override { return phys_read_type(address, value); }
    Result phys_read(const PhysAddress address, u32& value) const override { return phys_read_type(address, value); }
    Result phys_read(const PhysAddress address, u64& value) const override { return phys_read_type(address, value); }
    Result phys_read(const PhysAddress address, u128& value) const override { return phys_read_type(address, value); }

    Result phys_read(const PhysAddress pa, size_t len, void *bytes) const override {
        FIND_DEVICE(pa, len)
        mapping.m_device->read();
        return mapping.m_device->read(device_offset, len, bytes);
    }

    Result phys_write(const PhysAddress address, u8 value) override { return phys_write_type(address, value); }
    Result phys_write(const PhysAddress address, u16 value) override { return phys_write_type(address, value); }
    Result phys_write(const PhysAddress address, u32 value) override { return phys_write_type(address, value); }
    Result phys_write(const PhysAddress address, u64 value) override { return phys_write_type(address, value); }
    Result phys_write(const PhysAddress address, u128 value) override { return phys_write_type(address, value); }

    Result phys_write(const PhysAddress pa, size_t len, const void *bytes) override {
        FIND_DEVICE(pa, len)
        mapping.m_device->write();
        return mapping.m_device->write(device_offset, len, bytes);
    }

    Result phys_complex_operation(const PhysAddress pa, size_t len, MemoryOperation& op) override {
        FIND_DEVICE(pa, len)
        mapping.m_device->complex_op();
        return mapping.m_device->complex_operation(device_offset, len, op);
    }

    void dump_mapping(const DumpFormatter& out) const override;

    // ovverride virt_fetch_code for using core i-cache
    Result virt_fetch_code(Core &core, const VirtAddress va, size_t len, void *data) const override;
    void dump_statistic(const DumpFormatter& out) const;
    Core *get_bootstrap_core(void) const { return m_DeviceArray->get_bootstrap_core(); }
    void FlushTranslationBuffer(void) { return m_DeviceArray->FlushTranslationBuffer(); }
    void FlushTranslationBuffer(u64 address) { return m_DeviceArray->FlushTranslationBuffer(address); }
    void activate_execution(void) { return m_DeviceArray->activate_execution(*this); }
    Result broadcast_interrupt(Result ivec) { return m_DeviceArray->broadcast_interrupt(ivec); }
    void RunMemoryTests(std::ostream& os);
    Result dump_virt_map(const PageTableCtrl &mmu, const DumpFormatter& out);
    Result add_memory_mapping(const PhysAddress pa, PhysMemoryMapping& range, bool is_memory);
    Result StartEmulation(const Configuration& configuration, std::istream& input, std::ostream& out);
    void WaitFinishEmulation(std::ostream& out);
    void Clear();
    Result Setup(const Configuration& configuration);
    std::optional<PhysAddress> alloc_page(void);
    Result free_page(PhysAddress phys_address, size_t pagesize);
    void Interactive(std::ostream& out);
    void JoinAllCores(void);
    void activate_execution(Core *core);
    Result activate_execution_handler(Core *core);
    void dump(const PageTableCtrl &mmu, std::ostream& out);
    boost::intrusive_ptr<DeviceVideo> GetVideoDevice(void) { return m_video; }
    const PageTableCtrl& getPageTableAddress(void) const { return get_bootstrap_core()->getPageTableAddress(); }

    template<typename helper>
    std::expected<PhysAddress, Result> TranslateAddress(Core &core, const VirtAddress va, u64 requested_rights, u64 unexpected_rights) const {
        // Whole system translation is based on per-core TLB settings
        return core.TranslateAddress<helper>(*this, va, requested_rights, unexpected_rights);
    }

    template<typename Archive> void serialize(Archive& ar, const unsigned int UNUSED(version)) {
        LOG_DEBUG(LOG_SERIALIZATION) << "enter";
        ar & BOOST_SERIALIZATION_NVP(m_NumAllocatedPages);
    }

private:
    Result InsertPage(const PageTableCtrl &mmu, u64 virt_address, const PhysAddress pa, u64 attributes);
    Result VirtualMap(const PageTableCtrl &mmu, const VirtAddress va_base, const PhysAddress pa, u64 size, u64 attributes);
    Result VirtualAllocate(const PageTableCtrl &mmu, u64 base, u64 size, u64 attributes);
    Result VirtualProtect(const PageTableCtrl &mmu, u64 base, u64 size, u64 attributes);
    Result VirtualFree(const PageTableCtrl &mmu, u64 base, u64 size);
    Result LoadSegment(Core& core, u64 base, size_t size, const u8 *data, u64 final_rights);
    Result LoadModule(Core& core, const u64 vbase, std::istream& input, ExeFileHeader& header);
    Result PrepareThread(Core& core, const u64 module_base, const ExeFileHeader& header);
    Result dump_virt_map_sub_dir(const PageTableCtrl &mmu, const DumpFormatter& out, const PhysAddress pta, u64 base, u64& used, u64& extra_used, int level);

    template<typename TYPE> Result phys_read_type(const PhysAddress pa, TYPE& data) const {
        FIND_DEVICE(pa, sizeof(TYPE))
        mapping.m_device->read();
        return mapping.m_device->read(device_offset, data);
    }

    template<typename TYPE> Result phys_write_type(const PhysAddress pa, TYPE data) {
        FIND_DEVICE(pa, sizeof(TYPE))
        mapping.m_device->write();
        return mapping.m_device->write(device_offset, data);
    }

private:
    boost::intrusive_ptr<DeviceArray>      m_DeviceArray;
    boost::intrusive_ptr<DeviceVideo>      m_video;
    phys_memory_map                        m_phys_memory_map;
    // non-serializable
    std::atomic<int>                       m_CoreNumber;
    std::vector<std::future<Result>>       m_Tasks;
    unsigned                               m_configuration_flags;
    unsigned                               m_bits_per_physical_address;
    size_t                                 m_NumAllocatedPages;
};

} // namespace postrisc
