#pragma once

#include "AddressSpace.hpp"
#include "TranslationHelpers.hpp"
#include "Core.hpp"

namespace postrisc {

#define CHECK_ALIGNMENT_VAR(helper, address, size)                \
    if (unlikely((address.get_address() | size) & (size - 1))) {  \
        LOG_ERROR(LOG_EXCEPTION)                                  \
            << "unaligned address: " << address                   \
            << " size=" << size;                                  \
        return helper::unaligned_address();                       \
    }                                                             \

#define CHECK_ALIGNMENT(helper, address, size)                    \
    if constexpr (size > 1) {                                     \
        CHECK_ALIGNMENT_VAR(helper, address, size)                \
    }

/***************************************************************************
* AddressSpace-derived specializations implement raw interfaces
* (single usermode app or whole system)
* this template class translates MMU interface:
*    fetch, read, write, complex_operation,
*    read_finalized, read_backing_store, write_backing_store, translate
* into raw memory interface:
*    read, write, complex_operation, translate
* usage:
*    IMPL : public ManagedAddressSpace<IMPL>
*
* DerivedT: should implement:
*    TranslateAddress
***************************************************************************/

template<typename DerivedT>
class ManagedAddressSpace : public AddressSpace {
public:
    explicit ManagedAddressSpace(u32 bits_per_page_offset)
        : AddressSpace(bits_per_page_offset) {}

    ~ManagedAddressSpace(void) override {};

    Result virt_fetch_code(Core& core, const VirtAddress va, size_t len, void *data) const override {
        LOG_DEBUG(LOG_ICACHE) << "fetch: " << va;
        CHECK_ALIGNMENT(InstructionHelper, va, sizeof(Bundle));
        const std::expected<PhysAddress, Result> pa =
        derived()->template TranslateAddress<InstructionHelper>(core, va,
            VM_PAGE_RIGHT_EXECUTE | VM_PAGE_RIGHT_FINAL,
            VM_PAGE_RIGHT_READ | VM_PAGE_RIGHT_WRITE | VM_PAGE_RIGHT_BACKING_STORE);

        if (!pa) return pa.error();
        return derived()->DerivedT::phys_read(pa.value(), len, data);
    }

    Result virt_read(Core& core, const VirtAddress va, u8& value) const override { return virt_read_type(core, va, value); }
    Result virt_read(Core& core, const VirtAddress va, u16& value) const override { return virt_read_type(core, va, value); }
    Result virt_read(Core& core, const VirtAddress va, u32& value) const override { return virt_read_type(core, va, value); }
    Result virt_read(Core& core, const VirtAddress va, u64& value) const override { return virt_read_type(core, va, value); }
    Result virt_read(Core& core, const VirtAddress va, u128& value) const override { return virt_read_type(core, va, value); }

    Result virt_write(Core& core, const VirtAddress va, u8 data) override { return virt_write_type(core, va, data); }
    Result virt_write(Core& core, const VirtAddress va, u16 data) override { return virt_write_type(core, va, data); }
    Result virt_write(Core& core, const VirtAddress va, u32 data) override { return virt_write_type(core, va, data); }
    Result virt_write(Core& core, const VirtAddress va, u64 data) override { return virt_write_type(core, va, data); }
    Result virt_write(Core& core, const VirtAddress va, u128 data) override { return virt_write_type(core, va, data); }

    Result virt_read_finalized(Core& core, const VirtAddress va, u32& data) const override { return virt_read_finalized_type(core, va, data); }
    Result virt_read_finalized(Core& core, const VirtAddress va, u64& data) const override { return virt_read_finalized_type(core, va, data); }

    Result virt_read_backing_store(Core& core, const VirtAddress va, size_t len, void *data) const override {
        LOG_DEBUG(LOG_LOAD)
            << "read backstore: len=" << len
            << " addr=" << va;

        CHECK_ALIGNMENT_VAR(BackstoreHelper, va, len);

        const std::expected<PhysAddress, Result> pa = derived()->template TranslateAddress<BackstoreHelper>(core, va,
            VM_PAGE_RIGHT_BACKING_STORE | VM_PAGE_RIGHT_FINAL,
            VM_PAGE_RIGHT_WRITE | VM_PAGE_RIGHT_EXECUTE); // usual read is allowed

        if (!pa) return pa.error();
        return derived()->DerivedT::phys_read(pa.value(), len, data);
    }

    Result virt_write_backing_store(Core& core, const VirtAddress va, size_t len, const void *data) override {
        LOG_DEBUG(LOG_STORE)
            << "write backstore: len=" << len
            << " addr=" << va;
        CHECK_ALIGNMENT_VAR(BackstoreHelper, va, len);

        // VM_PAGE_RIGHT_READ is allowed for backtrace reconstruction, so not listed in `unexpected_rights`
        const std::expected<PhysAddress, Result> pa = derived()->template TranslateAddress<BackstoreHelper>(core, va,
            VM_PAGE_RIGHT_BACKING_STORE | VM_PAGE_RIGHT_FINAL,
            VM_PAGE_RIGHT_WRITE | VM_PAGE_RIGHT_EXECUTE);

        if (!pa) return pa.error();
        return derived()->DerivedT::phys_write(pa.value(), len, data);
    }

    Result virt_complex_operation(Core& core, const VirtAddress va, size_t len, u64 requested_rights,
                                 u64 unexpected_rights, MemoryOperation& op) override {
        LOG_DEBUG(LOG_STORE)
            << "complex_operation: len=" << len
            << " addr=" << get_decoder().get_address_info(va.get_address());

        CHECK_ALIGNMENT_VAR(DataHelper, va, len);

        const std::expected<PhysAddress, Result> pa =
            derived()->template TranslateAddress<DataHelper>(core, va, requested_rights, unexpected_rights);

        if (!pa) return pa.error();

        return derived()->DerivedT::phys_complex_operation(pa.value(), len, op);
    }

    std::expected<PhysAddress, Result> virt_translate(Core& core, const VirtAddress va) const override {
        return derived()->template TranslateAddress<DataHelper>(core, va, 0, 0);
    }

private:
    DerivedT *derived(void) { return static_cast<DerivedT*>(this); }
    const DerivedT *derived(void) const { return static_cast<const DerivedT*>(this); }

    template<typename TYPE> Result virt_read_type(Core& core, const VirtAddress va, TYPE& data) const {
        LOG_DEBUG(LOG_LOAD) << "read: " << sizeof(TYPE)
            << ' ' << get_decoder().get_address_info(va.get_address());

        if constexpr (sizeof(TYPE) > sizeof(u8)) {
            if (unlikely((va.get_address() & (sizeof(TYPE) - 1)) != 0)) {
                 return virt_read_unaligned<TYPE>(core, va, data);
            }
        }
        const std::expected<PhysAddress, Result> pa =
            derived()->template TranslateAddress<DataHelper>(core, va,
                VM_PAGE_RIGHT_READ, VM_PAGE_RIGHT_NONE);
        if (!pa) return pa.error();
        auto result = derived()->DerivedT::phys_read(pa.value(), data);
        LOG_DEBUG(LOG_LOAD) << "value: " << fmt::data_logger(&data, sizeof(data));
        return result;
    }

    template<typename TYPE> Result virt_read_finalized_type(Core& core, const VirtAddress va, TYPE& data) const {
        LOG_DEBUG(LOG_LOAD) << "read_finalized: " << sizeof(TYPE)
            << ' ' << get_decoder().get_address_info(va.get_address());
        CHECK_ALIGNMENT(DataHelper, va, sizeof(TYPE));
        const std::expected<PhysAddress, Result> pa =
            derived()->template TranslateAddress<DataHelper>(core, va,
                VM_PAGE_RIGHT_READ | VM_PAGE_RIGHT_FINAL,
                VM_PAGE_RIGHT_EXECUTE | VM_PAGE_RIGHT_WRITE | VM_PAGE_RIGHT_BACKING_STORE);
        if (!pa) return pa.error();
        const Result result = derived()->DerivedT::phys_read(pa.value(), data);
        LOG_DEBUG(LOG_LOAD) << "value: " << fmt::data_logger(&data, sizeof(data));
        return result;
    }

    template<typename TYPE>
    Result virt_read_unaligned(Core& core, const VirtAddress va, TYPE& data) const {
        LOG_DEBUG(LOG_EXCEPTION) << "unaligned addr=" << va;
        core.pm_unaligned_read.report_event();

        const size_t rest = va.get_address() & (sizeof(TYPE) - 1);
        assert(rest != 0);

        union {
           TYPE value;
           std::byte array[sizeof(TYPE)];
        } u;

        const std::expected<PhysAddress, Result> pa =
            derived()->template TranslateAddress<DataHelper>(core, va, VM_PAGE_RIGHT_READ, VM_PAGE_RIGHT_NONE);
        if (!pa) return pa.error();

        Result result = derived()->DerivedT::phys_read(pa.value(), sizeof(TYPE) - rest, u.array);
        CHECK_RESULT(result);

        VirtAddress va_next(va.get_address() + sizeof(TYPE) - rest);
        const std::expected<PhysAddress, Result> pa_next =
            derived()->template TranslateAddress<DataHelper>(core, va_next, VM_PAGE_RIGHT_READ, VM_PAGE_RIGHT_NONE);
        if (!pa_next) return pa_next.error();

        result = derived()->DerivedT::phys_read(pa_next.value(), rest, &u.array[sizeof(TYPE) - rest]);
        CHECK_RESULT(result);

        data = u.value;
        return Result::ok();
    }

    template<typename TYPE> Result virt_write_type(Core& core, const VirtAddress va, TYPE data) {
        LOG_DEBUG(LOG_STORE) << "write: " << sizeof(TYPE)
                             << ' ' << get_decoder().get_address_info(va.get_address());

        if constexpr (sizeof(TYPE) > 1) {
            if (unlikely((va.get_address() & (sizeof(TYPE) - 1)) != 0)) {
                return virt_write_unaligned<TYPE>(core, va, data);
            }
        }
        const std::expected<PhysAddress, Result> pa =
            derived()->template TranslateAddress<DataHelper>(core, va,
                VM_PAGE_RIGHT_WRITE, VM_PAGE_RIGHT_EXECUTE | VM_PAGE_RIGHT_BACKING_STORE);
        if (!pa) return pa.error();
        const Result result = derived()->DerivedT::phys_write(pa.value(), data);
        LOG_DEBUG(LOG_STORE) << "value: " << fmt::data_logger(&data, sizeof(data));
        return result;
    }

    template<typename TYPE>
    Result virt_write_unaligned(Core& core, const VirtAddress va, TYPE data) {
        LOG_DEBUG(LOG_EXCEPTION) << "unaligned addr=" << va;
        core.pm_unaligned_write.report_event();

        const size_t rest = va.get_address() & (sizeof(TYPE) - 1);
        assert(unlikely(rest != 0));

        union {
           TYPE value;
           std::byte array[sizeof(TYPE)];
        } u;
        u.value = data;

        const std::expected<PhysAddress, Result> pa =
            derived()->template TranslateAddress<DataHelper>(core, va,
                VM_PAGE_RIGHT_WRITE, VM_PAGE_RIGHT_EXECUTE | VM_PAGE_RIGHT_BACKING_STORE);

        if (!pa) return pa.error();

        const Result result = derived()->DerivedT::phys_write(pa.value(), sizeof(TYPE) - rest, u.array);
        CHECK_RESULT(result);

        const VirtAddress va_next(va.get_address() + sizeof(TYPE) - rest);
        const std::expected<PhysAddress, Result> pa_next =
            derived()->template TranslateAddress<DataHelper>(core, va_next,
                VM_PAGE_RIGHT_WRITE, VM_PAGE_RIGHT_EXECUTE | VM_PAGE_RIGHT_BACKING_STORE);

        if (!pa_next) return pa_next.error();

        return derived()->DerivedT::phys_write(pa_next.value(), rest, &u.array[sizeof(TYPE) - rest]);
    }
};

} // namespace postrisc
