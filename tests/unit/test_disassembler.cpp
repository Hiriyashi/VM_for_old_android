#include "core/assembler.hpp"
#include "core/disassembler.hpp"
#include "core/interpreter.hpp"
#include "runtime/vm_state.hpp"

#include <cassert>
#include <sstream>
#include <string>
#include <vector>

int main() {
    const std::vector<std::string> files = {
        SOURCE_DIR "/examples/loop.vm",
        SOURCE_DIR "/examples/functions.vm",
        SOURCE_DIR "/tests/programs/fib.vm",
        SOURCE_DIR "/tests/programs/call_chain.vm",
        SOURCE_DIR "/tests/programs/enter_leave.vm"
    };

    for (const std::string& path : files) {
        vm::Program orig = vm::Assembler::assembleFile(path);
        const std::string listing1 = vm::Disassembler::disassemble(orig);
        vm::Program rt = vm::Assembler::assembleText(listing1);
        const std::string listing2 = vm::Disassembler::disassemble(rt);
        assert(listing1 == listing2);

        vm::VmState s1, s2;
        std::ostringstream o1, o2;
        vm::Interpreter i1(s1, std::cin, o1);
        vm::Interpreter i2(s2, std::cin, o2);
        i1.run(orig);
        i2.run(rt);
        assert(o1.str() == o2.str());
    }

    return 0;
}
