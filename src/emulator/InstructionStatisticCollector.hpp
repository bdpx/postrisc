#pragma once

#include "arch/opcode.hpp"

namespace postrisc {

class InstructionStatisticCollector {
public:
    InstructionStatisticCollector(void) {
        m_stat.fill(0);
    }

    void count(EInstructionID id) { m_stat[id]++; }
    void dump(u64 cmd1, u64 cmd2, std::ostream& out, bool html, std::string_view title) const;

private:
    std::array<u64, INSTRUCTION_LIST_SIZE> m_stat;
};

} // namespace postrisc
