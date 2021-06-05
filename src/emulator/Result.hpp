#pragma once

#include "util/common.hpp"
#include "arch/instruction_fields.hpp"

namespace postrisc {

// interruption vector table
enum {
    bits_per_vector_num         = 8,     // 256 interruption handlers in vector table
    bits_per_vector_handler     = 10,    // 1024 bytes (64 bundles or 192 slots) per vector table handler
    bits_per_iva_alignment      = bits_per_vector_num + bits_per_vector_handler,
// external interrupts
    bits_per_int_vector         = 10,   // 1024 external interrupt vectors
    bits_per_interrupt_priority = 5,
    bits_per_processor_id       = 16,
    bits_per_delivery_mode      = 3,
};

/***************************************************************************
*  interruptions in priority order
***************************************************************************/

#define DECLARE_INTERRUPTION_VECTORS(X) \
    X(machine_check) \
    X(nonmaskable_interrupt) \
    X(external_interrupt) \
    X(device_error) \
    X(instruction_unaligned_address) \
    X(instruction_invalid_address) \
    X(instruction_page_not_present) \
    X(instruction_access_right) \
    X(instruction_debug) \
    X(illegal_instruction) \
    X(general_protection) \
    X(invalid_parameter) \
    X(divide_by_zero) \
    X(software_double_exception) \
    X(backstore_unaligned_address) \
    X(backstore_invalid_address) \
    X(backstore_page_not_present) \
    X(backstore_access_right) \
    X(backstore_debug) \
    X(data_unaligned_address) \
    X(data_invalid_address) \
    X(data_page_not_present) \
    X(data_access_right) /* last error */ \
    X(data_debug) /* first trap */ \
    X(halt) \
    X(floating_point_trap) \
    X(single_step_trap)

class [[nodiscard]] Result {
public:
enum CEventEnum : i32 {
    taken_branch = -1,
    continue_execution = 0,
#define INTERRUPTION_VECTORS_ENUM_X(name) name,
    DECLARE_INTERRUPTION_VECTORS(INTERRUPTION_VECTORS_ENUM_X)
};

    Result(void) {}
    // cppcheck-suppress-begin noExplicitConstructor
    constexpr Result(CEventEnum code) : m_Code(code) {}
    // cppcheck-suppress-end noExplicitConstructor

    static constexpr Result ok(void) { return Result(Result::continue_execution); }
    // Allow conversion to enum
    constexpr operator CEventEnum() const { return m_Code; }
    // Prevent usage as: if(result)
    explicit operator bool() const = delete;

    static Result ConvertFromVector(u32 vector) { return Result(static_cast<CEventEnum>(vector)); }
    bool continuable(void) const { return m_Code == continue_execution; }
    bool is_taken_branch(void) const { return m_Code == taken_branch; }
    bool success(void) const { return m_Code <= continue_execution; }
    bool IsFault(void) const { return m_Code > continue_execution && m_Code < data_debug; }
    bool IsTrap(void) const { return m_Code >= data_debug; }
    bool halted(void) const { return m_Code == halt; }
    u32 GetVector(void) const { return static_cast<u32>(m_Code); }

    std::string_view GetInterruptionName(void) const {
        switch (m_Code) {
            case taken_branch:       return "taken_branch";
            case continue_execution: return "continue_execution";
#define NAME_X(name) case name: return #name;
    DECLARE_INTERRUPTION_VECTORS(NAME_X)
#undef NAME_X
        }
        return "unknown interruption";
    }

    bool operator == (const Result r) const { return m_Code == r.m_Code; }
    bool operator != (const Result r) const { return m_Code != r.m_Code; }
    bool operator == (const Result::CEventEnum r) const { return m_Code == r; }
    bool operator != (const Result::CEventEnum r) const { return m_Code != r; }

    friend std::ostream& operator<<(std::ostream& out, Result r) {
        return out << r.m_Code << '(' << r.GetInterruptionName() << ')';
    }

private:
    CEventEnum m_Code;
};

#define CHECK_RESULT(STMT)                                               \
    do {                                                                 \
        const Result result__ = (STMT);                                  \
        if (unlikely(!result__.continuable())) { return result__; }      \
    } while (0)


static_assert(static_cast<u32>(Result::single_step_trap) <= (1U << bits_per_vector_num));

} // namespace postrisc
