#include <boost/test/unit_test.hpp>

#include "util/common.hpp"
#include "arch/Bundle.hpp"
#include "arch/isa.hpp"
#include "disassembler/Decoder.hpp"
#include "assembler/Assembler.hpp"

namespace postrisc {

class AssemblerTester : public Assembler {
public:
    AssemblerTester(const Decoder& decoder_) : Assembler(decoder_) {}
    ~AssemblerTester() {}

    InstructionDouble Assemble(const std::string& string);
    InstructionDouble AssembleBranch(const std::string& string, const std::string& labelName,
                          i64 ip, i64 offset, u32 sectionId = ESectionId_code);

    // declare methods for all assembler formats
#define DECLARE_TEST_HANDLER_X(NAME, fields) void Test_##NAME(EInstructionID name, EInstructionID realInsnId);
    DECLARE_ASM_FORMATS(DECLARE_TEST_HANDLER_X)

    // definition of test handler
#define DEFINE_TEST_HANDLER(NAME) void AssemblerTester::Test_##NAME(EInstructionID name, EInstructionID realInsnId)
};

InstructionDouble
AssemblerTester::Assemble(const std::string& string)
{
    Setup();

    std::istringstream input(string);
    Tokenizer::Init();
    TokenizeInput(input);

    init_pass(EAssemblerPass::link);

    BOOST_TEST(IsNextRowExist());

    InstructionDouble cmd(0, 0);
    BOOST_CHECK_NO_THROW(CompileCode(0, cmd));
    return cmd;
}

InstructionDouble
AssemblerTester::AssembleBranch(const std::string& string, const std::string& labelName,
    i64 ip, i64 offset, u32 sectionId)
{
    Setup();

    std::istringstream input(string);
    Tokenizer::Init();
    TokenizeInput(input);

    init_pass(EAssemblerPass::link);

    BOOST_TEST(IsNextRowExist());

    const ParserToken token = AddIdentifier(labelName);
    AssemblerIdentifier& id = GetIdentifierInfo(token.GetData());

    id.SetSectionInfo(sectionId, offset);

    InstructionDouble cmd(0, 0);
    BOOST_CHECK_NO_THROW(CompileCode(ip, cmd));
    return cmd;
}

DEFINE_TEST_HANDLER(noargs)
{
    // no cases, just mnem without args
    std::ostringstream ss;

    ss << name
       << "\n";

    const InstructionDouble insn = Assemble(ss.str());
    BOOST_TEST(GetInstructionLength() == cmd_short);
    BOOST_TEST(insn.decode() == realInsnId, name);
}

DEFINE_TEST_HANDLER(r2)
{
    // mnem ra, rb
    static const struct {
      EGeneralRegister ra, rb;
    } test_cases[] = {
        { reg_r0,  reg_sp },
        { reg_r10, reg_g0 },
        { reg_r20, reg_gz },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(r2rm)
{
    // mnem ra, rb, rm
    static const struct {
      EGeneralRegister ra, rb;
      RoundingMode rm;
    } test_cases[] = {
        { reg_r30, reg_r112, RoundingMode::DYN },
        { reg_r10, reg_g0,   RoundingMode::RNE },
        { reg_r20, reg_gz,   RoundingMode::RDN },
        { reg_r20, reg_gz,   RoundingMode::RUP },
        { reg_r20, reg_gz,   RoundingMode::RTZ },
        { reg_r20, reg_gz,   RoundingMode::RMM },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << RoundingMode2Str(test.rm)
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.GetRoundingMode() == test.rm);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(r3rm)
{
    // mnem ra, rb, rc, rm
    static const struct {
      EGeneralRegister ra, rb, rc;
      RoundingMode rm;
    } test_cases[] = {
        { reg_r30, reg_r112, reg_r45, RoundingMode::DYN },
        { reg_r10, reg_g0,   reg_r45, RoundingMode::RNE },
        { reg_r20, reg_gz,   reg_r45, RoundingMode::RDN },
        { reg_r20, reg_gz,   reg_r45, RoundingMode::RUP },
        { reg_r20, reg_gz,   reg_r45, RoundingMode::RTZ },
        { reg_r20, reg_gz,   reg_r45, RoundingMode::RMM },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << ", "
           << RoundingMode2Str(test.rm)
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.GetRoundingMode() == test.rm);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(r4rm)
{
    // mnem ra, rb, rc, rd, rm
    static const struct {
      EGeneralRegister ra, rb, rc, rd;
      RoundingMode rm;
    } test_cases[] = {
        { reg_r30, reg_r112, reg_r45, reg_r23, RoundingMode::DYN },
        { reg_r10, reg_g0,   reg_r45, reg_r23, RoundingMode::RNE },
        { reg_r20, reg_gz,   reg_r45, reg_r23, RoundingMode::RDN },
        { reg_r20, reg_gz,   reg_r45, reg_r23, RoundingMode::RUP },
        { reg_r20, reg_gz,   reg_r45, reg_r23, RoundingMode::RTZ },
        { reg_r20, reg_gz,   reg_r45, reg_r23, RoundingMode::RMM },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << ", "
           << '%' << test.rd
           << ", "
           << RoundingMode2Str(test.rm)
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.rd() == test.rd);
        BOOST_TEST(insn.GetRoundingMode() == test.rm);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(fence)
{
    // mnem mo
    static const struct {
      MemoryOrdering mo;
    } test_cases[] = {
        { MemoryOrdering::ACQUIRE },
        { MemoryOrdering::RELEASE },
        { MemoryOrdering::ACQ_REL },
        { MemoryOrdering::SEQ_CST },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << MemoryOrdering2Str(test.mo)
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.GetMemoryOrdering() == test.mo);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(r2mo)
{
    // mnem ra, rb, rc, mo
    static const struct {
      EGeneralRegister ra, rb;
      MemoryOrdering mo;
    } test_cases[] = {
        { reg_r30, reg_r112, MemoryOrdering::RELAXED },
        { reg_r10, reg_g0,   MemoryOrdering::ACQUIRE },
        { reg_r20, reg_gz,   MemoryOrdering::RELEASE },
        { reg_r20, reg_gz,   MemoryOrdering::ACQ_REL },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << MemoryOrdering2Str(test.mo)
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.GetMemoryOrdering() == test.mo);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(r3mo)
{
    // mnem ra, rb, rc, mo
    static const struct {
      EGeneralRegister ra, rb, rc;
      MemoryOrdering mo;
    } test_cases[] = {
        { reg_r30, reg_r112, reg_r33, MemoryOrdering::RELAXED },
        { reg_r10, reg_g0,   reg_r33, MemoryOrdering::ACQUIRE },
        { reg_r20, reg_gz,   reg_r33, MemoryOrdering::RELEASE },
        { reg_r20, reg_gz,   reg_r33, MemoryOrdering::ACQ_REL },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << ", "
           << MemoryOrdering2Str(test.mo)
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.GetMemoryOrdering() == test.mo);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(r4mo)
{
    // mnem ra, rb, rc, rd, mo
    static const struct {
      EGeneralRegister ra, rb, rc, rd;
      MemoryOrdering mo;
    } test_cases[] = {
        { reg_r30, reg_r112, reg_r33, reg_r45, MemoryOrdering::RELAXED },
        { reg_r10, reg_g0,   reg_r33, reg_r45, MemoryOrdering::ACQUIRE },
        { reg_r20, reg_gz,   reg_r33, reg_r45, MemoryOrdering::RELEASE },
        { reg_r20, reg_gz,   reg_r33, reg_r45, MemoryOrdering::ACQ_REL },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << ", "
           << '%' << test.rd
           << ", "
           << MemoryOrdering2Str(test.mo)
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.rd() == test.rd);
        BOOST_TEST(insn.GetMemoryOrdering() == test.mo);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(Rbc)
{
    // mnem   rb, rc
    static const struct {
      EGeneralRegister rb, rc;
    } test_cases[] = {
        { reg_r6,  reg_r65 },
        { reg_r10, reg_g0 },
        { reg_r20, reg_gz },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(r3scale)
{
    // mnem  ra, rb, rc, scale
    static const struct {
      EGeneralRegister ra, rb, rc;
      unsigned scale;
    } test_cases[] = {
        { reg_r42, reg_r52, reg_r20, 0 },
        { reg_r1,  reg_r12, reg_r13, 2 },
        { reg_r12, reg_r22, reg_g0,  1 },
        { reg_r13, reg_r33, reg_gz,  3 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << ", "
           << test.scale
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.GetIndexedScale() == test.scale);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(RbcScale)
{
    // mnem  rb, rc, scale
    static const struct {
      EGeneralRegister rb, rc;
      unsigned scale;
    } test_cases[] = {
        {  reg_r1,  reg_sp, 2 },
        {  reg_r12, reg_g0, 3 },
        {  reg_r13, reg_gz, 4 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << ", "
           << test.scale
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.GetIndexedScale() == test.scale);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(alloc)
{
    // mnem   framesize
    static const struct {
      unsigned rb;
    } test_cases[] = {
        { 6 },
        { 10 },
        { 20 },
        { 120 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << test.rb
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.GetFrameSize() == test.rb);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(allocsp)
{
    // mnem   framesize, uimm21
    static const struct {
      unsigned rb;
      unsigned imm;
    } test_cases[] = {
        { reg_r6,   0 },
        { reg_r10,  123 },
        { reg_r20,  34 },
        { reg_g0,   4000 },
        { reg_g0,   1004000 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << test.rb
           << ", "
           << test.imm
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.GetFrameSize() == test.rb);
        BOOST_TEST(insn.get_bin_uimm() == test.imm);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(r3)
{
    // mnem ra, rb, rc
    static const struct {
      EGeneralRegister ra, rb, rc;
    } test_cases[] = {
        { reg_r0,  reg_r1,  reg_sp },
        { reg_r10, reg_r12, reg_g0 },
        { reg_r20, reg_r13, reg_gz },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(r2s1)
{
    // mnem ra, rc, shamt
    static const struct {
      EGeneralRegister ra, rb;
      unsigned shamt;
    } test_cases[] = {
        { reg_r0,  reg_r1,   0 },
        { reg_r10, reg_r12, 12 },
        { reg_r20, reg_r13, 63 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test.shamt
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.get_shamt_c() == test.shamt);
        BOOST_TEST(insn.decode() == realInsnId, name);
    }
}

DEFINE_TEST_HANDLER(r4)
{
    // add.add ra, rb, rc, rd
    static const struct {
      EGeneralRegister ra, rb, rc, rd;
    } test_cases[] = {
        { reg_r0,  reg_r1,  reg_r33,  reg_sp },
        { reg_r10, reg_r12, reg_r57,  reg_g0 },
        { reg_r20, reg_r13, reg_r118, reg_gz },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << ", "
           << '%' << test.rd
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.rd() == test.rd);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(r3s1)
{
    // mnem ra, rb, rc, shamt
    static const struct {
      EGeneralRegister ra, rb, rc;
      unsigned shamt;
    } test_cases[] = {
        { reg_r0,  reg_r1,  reg_r33,   0 },
        { reg_r10, reg_r12, reg_r57,  63 },
        { reg_r20, reg_r13, reg_r118, 32 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << ", "
           << test.shamt
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.get_shamt_d() == test.shamt);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(r2s2)
{
    // mnem ra, rb, rc, sd
    static const struct {
      EGeneralRegister ra, rb;
      unsigned sc, sd;
    } test_cases[] = {
        { reg_r0,  reg_r1,  33, 0 },
        { reg_r10, reg_r12, 57, 63 },
        { reg_r20, reg_r13, 63, 32 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test.sc
           << ", "
           << test.sd
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.get_shamt_c() == test.sc);
        BOOST_TEST(insn.get_shamt_d() == test.sd);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(r3s2)
{
    // dep ra, rb, rc, sd, se
    static const struct {
      EGeneralRegister ra, rb, rc;
      unsigned sd, se;
    } test_cases[] = {
        { reg_r0,  reg_r1,  reg_r33, 0, 32 },
        { reg_r10, reg_r12, reg_r57, 63, 63 },
        { reg_r20, reg_r13, reg_r63, 32, 32 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << ", "
           << test.sd
           << ", "
           << test.se
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.get_shamt_d() == test.sd);
        BOOST_TEST(insn.get_shamt_e() == test.se);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(bin_simm)
{
    // addi ra, rb, simm21
    static const struct {
      EGeneralRegister ra, rb;
      int imm;
    } test_cases[] = {
        { reg_r0,  reg_r1,  -512000 },
        { reg_r10, reg_r12, -1 },
        { reg_r20, reg_r13, 512000 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test.imm
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.get_bin_simm() == test.imm);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(bin_uimm)
{
    // addi ra, rb, uimm21
    static const struct {
      EGeneralRegister ra, rb;
      unsigned imm;
    } test_cases[] = {
        { reg_r0,  reg_r1,  512000 },
        { reg_r10, reg_r12, 1 },
        { reg_r23, reg_r20, 2012000 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test.imm
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.get_bin_uimm() == test.imm);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(mid_bin_simm)
{
    // addi ra, rb, simm14
    static const struct {
      EGeneralRegister ra, rb;
      int imm;
    } test_cases[] = {
        { reg_r0,  reg_r1,  -8120 },
        { reg_r10, reg_r12, -1 },
        { reg_r20, reg_r13, 8120 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test.imm
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.get_mid_bin_simm() == test.imm);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(mid_bin_uimm)
{
    // addi ra, rb, uimm14
    static const struct {
      EGeneralRegister ra, rb;
      u32 imm;
    } test_cases[] = {
        { reg_r0,  reg_r1,  8120 },
        { reg_r10, reg_r12, 1 },
        { reg_r20, reg_r13, (1<<bits_per_mid_binimm)-1 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test.imm
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.get_mid_bin_uimm() == test.imm);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(nop)
{
    // nop U28
    static const struct {
      unsigned imm;
    } test_cases[] = {
        { 512000 },
        { 1 },
        { 12000 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << test.imm
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.get_ldi() == test.imm);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(cache_simm)
{
    // mnem rb, simm21
    static const struct {
      EGeneralRegister rb;
      int imm;
    } test_cases[] = {
        { reg_r0,  -512000 },
        { reg_r10, -1 },
        { reg_r20, 512000 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.rb
           << ", "
           << test.imm
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.get_bin_simm() == test.imm);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(retf)
{
    // retf uimm21
    static const struct {
      int imm;
    } test_cases[] = {
        { 1000000 },
        { 1 },
        { 512000 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << test.imm
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.get_bin_uimm() == test.imm);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(ldi)
{
    // mnem ra, simm28
    static const struct {
      EGeneralRegister ra;
      int imm;
    } test_cases[] = {
        { reg_r30,  -512000 },
        { reg_r102,      -1 },
        { reg_g0,    512000 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << test.imm
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.InstructionSingle::get_ldi() == test.imm);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(gmemx)
{
    // mnem ra, rb, rc, scale, disp10
    static const struct {
      EGeneralRegister ra, rb, rc;
      unsigned scale;
      int disp;
    } test_cases[] = {
        { reg_r0,  reg_r1,  reg_g0,  0, -56 },
        { reg_r10, reg_r12, reg_r33, 1,  -1 },
        { reg_r20, reg_r13, reg_r44, 2,  55 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << '%' << test.rc
           << ", "
           << test.scale
           << ", "
           << test.disp
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.rc() == test.rc);
        BOOST_TEST(insn.GetIndexedScale() == test.scale);
        BOOST_TEST(insn.InstructionSingle::GetIndexedDisplacement() == test.disp);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(fpclass)
{
    // mnem ra, rb, uimm10
    static const struct {
      EGeneralRegister ra, rb;
      unsigned classify_mask;
    } test_cases[] = {
        { reg_r20, reg_r1,   512 },
        { reg_r10, reg_r12,    1 },
        { reg_r20, reg_r13,  511 },
        { reg_r20, reg_r1,  1023 },
        { reg_r20, reg_r1,   500 },
        { reg_r10, reg_r12,    1 },
        { reg_r20, reg_r13, 1022 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test. classify_mask
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.GetFpClassifyMask() == test. classify_mask);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(special_reg)
{
    // mnem ra, gz, special_reg
    static const struct {
      EGeneralRegister ra;
      ESpecialRegister rs;
    } test_cases[] = {
        { reg_r20, reg_ip },
        { reg_r10, reg_fpscr },
        { reg_r20, reg_fault_bundle },
        { reg_r20, reg_pic_local_timer },
        { reg_r20, reg_fault_address },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << reg_gz
           << ", "
           << SPECIAL_REGISTER_ASM_PREFIX << test.rs
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.getSpecialRegisterImmediate() == static_cast<u64>(test.rs));
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(gmemu)
{
    // mnem ra, rb, simm10_nonzero
    static const struct {
      EGeneralRegister ra, rb;
      i64 stride;
    } test_cases[] = {
        { reg_r20, reg_r1,  -512 },
        { reg_r10, reg_r12,   -1 },
        { reg_r20, reg_r13,  511 },
        { reg_r20, reg_r1,  -412 },
        { reg_r20, reg_r1,   500 },
        { reg_r10, reg_r12,    1 },
        { reg_r20, reg_r13, -411 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test.stride
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.GetUpdateStride() == test.stride);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(RabS10)
{
    // mnem ra, rb, imm10_nonzero
    static const struct {
      EGeneralRegister ra, rb;
      i64 stride;
    } test_cases[] = {
        { reg_r20, reg_r1,  -512 },
        { reg_r10, reg_r12,   -1 },
        { reg_r20, reg_r13,  511 },
        { reg_r20, reg_r1,  -412 },
        { reg_r20, reg_r1,   500 },
        { reg_r10, reg_r12,    1 },
        { reg_r20, reg_r13, -411 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test.stride
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.GetUpdateStride() == test.stride);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(int)
{
    // mnem rb, imm10
    static const struct {
      EGeneralRegister rb;
      i64 stride;
    } test_cases[] = {
        { reg_r1,  -512 },
        { reg_r12,   -1 },
        { reg_r13,  511 },
        { reg_r1,  -412 },
        { reg_r1,   500 },
        { reg_r12,    1 },
        { reg_r13, -411 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.rb
           << ", "
           << test.stride
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.GetUpdateStride() == test.stride);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(nul_rr)
{
    // mnem ra, rb, dist_yes, dist_no
    static const struct {
      EGeneralRegister ra, rb;
      unsigned mask_yes, mask_no;
    } test_cases[] = {
        { reg_r0,  reg_r1,  23, 0 },
        { reg_r10, reg_r12, 17, 13 },
        { reg_r20, reg_r13, 23, 23 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test.mask_yes
           << ", "
           << test.mask_no
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.get_nullify_yes() == test.mask_yes);
        BOOST_TEST(insn.get_nullify_not() == test.mask_no);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(nul_rs)
{
    // mnem ra, sb, dist_yes, dist_no
    static const struct {
      EGeneralRegister ra;
      unsigned shamt;
      unsigned mask_yes, mask_no;
    } test_cases[] = {
        { reg_r0,   1, 13, 10 },
        { reg_r10, 12, 27, 13 },
        { reg_r20, 63, 23, 23 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << test.shamt
           << ", "
           << test.mask_yes
           << ", "
           << test.mask_no
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.get_shamt_b() == test.shamt);
        BOOST_TEST(insn.get_nullify_yes() == test.mask_yes);
        BOOST_TEST(insn.get_nullify_not() == test.mask_no);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(nul_simm)
{
    // mnem ra, simm11, dist_yes, dist_no
    static const struct {
      EGeneralRegister ra;
      int imm;
      unsigned mask_yes, mask_no;
    } test_cases[] = {
        { reg_r0,  -1024,  23, 10 },
        { reg_r10,    12,  23, 13 },
        { reg_r20,  1023,  13, 10 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << test.imm
           << ", "
           << test.mask_yes
           << ", "
           << test.mask_no
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.get_brc_simm() == test.imm);
        BOOST_TEST(insn.get_nullify_yes() == test.mask_yes);
        BOOST_TEST(insn.get_nullify_not() == test.mask_no);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(nul_uimm)
{
    // mnem ra, uimm11, dist_yes, dist_no
    static const struct {
      EGeneralRegister ra;
      unsigned imm;
      unsigned mask_yes, mask_no;
    } test_cases[] = {
        { reg_r0,  1024,  23, 10 },
        { reg_r10,   12,  23, 13 },
        { reg_r20, 2023,  13, 10 },
    };

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << test.imm
           << ", "
           << test.mask_yes
           << ", "
           << test.mask_no
           << "\n";

        const InstructionDouble insn = Assemble(ss.str());
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.get_brc_uimm() == test.imm);
        BOOST_TEST(insn.get_nullify_yes() == test.mask_yes);
        BOOST_TEST(insn.get_nullify_not() == test.mask_no);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(br_rr)
{
    // mnem ra, rb, label17
    static const struct {
      EGeneralRegister ra, rb;
      int ip;
      int offset;
    } test_cases[] = {
        { reg_r0,  reg_r33,  2, 44 },
        { reg_r10, reg_r12,  3, 23 },
        { reg_r20, reg_r13, 44,  3 },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << labelName
           << "\n";

        const int offset = test.offset * sizeof(Bundle);
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.GetBranchDisplacement() == test.offset - test.ip);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(loop)
{
    // mnem ra, rb, stride, label11
    static const struct {
      EGeneralRegister ra, rb;
      unsigned stride;
      int ip;
      int offset;
    } test_cases[] = {
        { reg_r0,  reg_r33,  1,  2, 44 },
        { reg_r10, reg_r12, 11,  3, 23 },
        { reg_r20, reg_r13, 64, 44,  3 },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << '%' << test.rb
           << ", "
           << test.stride
           << ", "
           << labelName
           << "\n";

        const int offset = test.offset * sizeof(Bundle);
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.GetLoopStride() == test.stride - 1);
        BOOST_TEST(insn.GetLoopDisplacement() == test.offset - test.ip);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(br_eh)
{
    // mnem  rb, label17
    static const struct {
      EGeneralRegister rb;
      int ip;
      int offset;
    } test_cases[] = {
        { reg_r33,  2, 44 },
        { reg_r12,  3, 23 },
        { reg_r13, 44,  3 },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.rb
           << ", "
           << labelName
           << "\n";

        const int offset = test.offset * sizeof(Bundle);
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.rb() == test.rb);
        BOOST_TEST(insn.GetBranchDisplacement() == test.offset - test.ip);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(br_rs)
{
    // mnem ra, shamt, label17
    static const struct {
      EGeneralRegister ra;
      unsigned shamt;
      int ip;
      int offset;
    } test_cases[] = {
        { reg_r0,  33,  2, 44 },
        { reg_r10, 12,  3, 23 },
        { reg_r20, 13, 44,  3 },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << test.shamt
           << ", "
           << labelName
           << "\n";

        const int offset = test.offset * sizeof(Bundle);
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.get_shamt_b() == test.shamt);
        BOOST_TEST(insn.GetBranchDisplacement() == test.offset - test.ip);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(br_simm)
{
    // mnem ra, simm11, label17
    static const struct {
      EGeneralRegister ra;
      int imm;
      int ip;
      int offset;
    } test_cases[] = {
        { reg_r0,    -33,  2, 44 },
        { reg_r10,  1000,  3, 23 },
        { reg_r20,   -13, 44,  3 },
        { reg_r10,   535,  3, 23 },
        { reg_r10, -1023,  3, 23 },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << test.imm
           << ", "
           << labelName
           << "\n";

        const int offset = test.offset * sizeof(Bundle);
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.get_brc_simm() == test.imm);
        BOOST_TEST(insn.ComputeBranchRelative(ip) == offset);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(br_uimm)
{
    // mnem ra, uimm11, label17
    static const struct {
      EGeneralRegister ra;
      unsigned imm;
      int ip;
      int offset;
    } test_cases[] = {
        { reg_r0,     33,  2, 44 },
        { reg_r10,  2000,  3, 23 },
        { reg_r20,    13, 44,  3 },
        { reg_r10,  1535,  3, 23 },
        { reg_r10,  2023,  3, 23 },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << test.imm
           << ", "
           << labelName
           << "\n";

        const int offset = test.offset * sizeof(Bundle);
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.get_brc_uimm() == test.imm);
        BOOST_TEST(insn.ComputeBranchRelative(ip) == offset);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(call)
{
    // mnem ra, label
    static const struct {
      EGeneralRegister ra;
      int ip;
      int offset;
    } test_cases[] = {
        { reg_r0,   2,  44 },
        { reg_r10,  3,  23 },
        { reg_r20, 444,  3 },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << labelName
           << "\n";

        const int offset = test.offset * sizeof(Bundle);
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.GetJumpDisplacement() == test.offset - test.ip);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(jmp)
{
    // mnem label
    static const struct {
      int ip;
      int offset;
    } test_cases[] = {
        { 22, 44 },
        { 33, 23 },
        { 444,  3 },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << labelName
           << "\n";

        const int offset = test.offset * sizeof(Bundle);
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.GetJumpDisplacement() == test.offset - test.ip);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(memrel)
{
    // mnem ra, label (forward 28 bit)
    static const struct {
      EGeneralRegister ra;
      int ip;
      int offset;
      ESectionId section;
    } test_cases[] = {
        { reg_r0,  112, 40004000, ESectionId_rodata },
        { reg_r10, 223, 23000000, ESectionId_rodata },
        { reg_r20, 44,     30000, ESectionId_data },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << labelName
           << "\n";

        const int offset = test.offset;
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset, test.section);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.ComputeForwardRelative(ip) == test.offset);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(write)
{
    // mnem label (forward 28 bit)
    static const struct {
      int ip;
      int offset;
      ESectionId section;
    } test_cases[] = {
        { 112, 40004000, ESectionId_rodata },
        { 223, 23000000, ESectionId_rodata },
        { 44,     30000, ESectionId_data },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << labelName
           << "\n";

        const int offset = test.offset;
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset, test.section);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ComputeForwardRelative(ip) == test.offset);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

DEFINE_TEST_HANDLER(ldarc)
{
    // mnem ra, label
    static const struct {
      EGeneralRegister ra;
      int ip;
      int offset;
      ESectionId section;
    } test_cases[] = {
        { reg_r0,  112, 40004000, ESectionId_rodata },
        { reg_r10, 223, 23000000, ESectionId_rodata },
        { reg_r20,  44,    30000, ESectionId_rodata },
    };

    const std::string labelName = "LabelName";

    for (const auto& test : test_cases) {
        std::ostringstream ss;

        ss << name
           << " "
           << '%' << test.ra
           << ", "
           << labelName
           << "\n";

        const i64 offset = test.offset * sizeof(Bundle);
        const i64 ip = test.ip * sizeof(Bundle);

        const InstructionDouble insn = AssembleBranch(ss.str(), labelName, ip, offset, test.section);
        BOOST_TEST(GetInstructionLength() == cmd_short);

        BOOST_TEST(insn.ra() == test.ra);
        BOOST_TEST(insn.GetJumpDisplacement() == test.offset - test.ip);
        BOOST_TEST(insn.decode() == realInsnId);
    }
}

// TODO
DEFINE_TEST_HANDLER(fldis) { UNREFERENCED_PARAMETER(name); UNREFERENCED_PARAMETER(realInsnId); }
DEFINE_TEST_HANDLER(fldid) { UNREFERENCED_PARAMETER(name); UNREFERENCED_PARAMETER(realInsnId); }

DEFINE_TEST_HANDLER(fldsr) { UNREFERENCED_PARAMETER(name); UNREFERENCED_PARAMETER(realInsnId); }
DEFINE_TEST_HANDLER(flddr) { UNREFERENCED_PARAMETER(name); UNREFERENCED_PARAMETER(realInsnId); }
DEFINE_TEST_HANDLER(fldqr) { UNREFERENCED_PARAMETER(name); UNREFERENCED_PARAMETER(realInsnId); }

/////////////////////////////////////////////////////////////////////////////////////
//
/////////////////////////////////////////////////////////////////////////////////////

BOOST_AUTO_TEST_CASE(TestAssembler)
{
    static const struct {
        void (AssemblerTester::*ptr)(EInstructionID name, EInstructionID realInsnId);
        EInstructionID origInsnId;
        u64       Tmplt;
    } test_cases[] = {
#define X(name, code, subset, format, descr) \
    { &AssemblerTester::Test_##format, insn_##name, INSN_TMPLT(name) },
    DECLARE_INSN_TABLE(X)
#undef X
    };

    Decoder decoder;
    for (const auto& test : test_cases) {
        if (asm_info[test.origInsnId].subset != instr_subset_group) {
            AssemblerTester tester(decoder);
            (tester.*test.ptr)(test.origInsnId, InstructionSingle(test.Tmplt).decode());
        }
    }
}

} // namespace postrisc
