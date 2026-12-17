#include "core/assembler.hpp"
#include "core/error.hpp"
#include "core/interpreter.hpp"
#include "core/verifier.hpp"
#include "runtime/vm_state.hpp"

#include <cassert>
#include <sstream>

int main() {
    // 1. Inheritance, INSTANCEOF, CHECKCAST
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/tests/programs/inheritance.vm");
        vm::Verifier::verifyOrThrow(prog);
        vm::VmState state;
        std::ostringstream out;
        vm::Interpreter vm(state, std::cin, out);
        vm.run(prog);
        assert(out.str() == "1\n5\n");
    }

    // 2. Arrays, LEN, AGET, ASET
    {
        vm::Program prog = vm::Assembler::assembleFile(SOURCE_DIR "/tests/programs/arrays.vm");
        vm::Verifier::verifyOrThrow(prog);
        vm::VmState state;
        std::ostringstream out;
        vm::Interpreter vm(state, std::cin, out);
        vm.run(prog);
        assert(out.str() == "3\n200\n");
    }

    // 3. Interned strings
    {
        vm::Heap heap(4096);
        vm::ObjectRegistry reg;
        auto* s1 = reg.internString(heap, "hello");
        auto* s2 = reg.internString(heap, "hello");
        assert(s1 == s2);
        assert(s1->length == 5);
    }

    // 4. Clearing a registry resets class IDs for a fresh VM execution.
    {
        vm::ObjectRegistry reg;
        assert(reg.registerClass(vm::ClassMeta{.name = "BeforeReset"}) == 0);
        reg.clear();
        assert(reg.registerClass(vm::ClassMeta{.name = "AfterReset"}) == 0);
        assert(reg.findClassByName("BeforeReset") == nullptr);
    }

    // 5. NullReference, IndexOutOfBounds, ClassCast errors
    {
        vm::Program nullProg = vm::Assembler::assembleText("MOV r0, 0\nLEN r1, r0\nHALT\n");
        vm::VmState s1;
        vm::Interpreter i1(s1);
        bool caughtNull = false;
        try { i1.run(nullProg); } catch (const vm::VmError& e) {
            caughtNull = (e.code() == vm::ErrorCode::NullReference);
        }
        assert(caughtNull);

        vm::Program oobProg = vm::Assembler::assembleText("NEWARR r0, 2\nAGET r1, r0, 5\nHALT\n");
        vm::VmState s2;
        vm::Interpreter i2(s2);
        bool caughtOob = false;
        try { i2.run(oobProg); } catch (const vm::VmError& e) {
            caughtOob = (e.code() == vm::ErrorCode::IndexOutOfBounds);
        }
        assert(caughtOob);

        vm::Program castProg = vm::Assembler::assembleText(
            ".class A\n.endclass\n.class B\n.endclass\nNEW r0, 0\nCHECKCAST r0, 1\nHALT\n");
        vm::VmState s3;
        vm::Interpreter i3(s3);
        bool caughtCast = false;
        try { i3.run(castProg); } catch (const vm::VmError& e) {
            caughtCast = (e.code() == vm::ErrorCode::ClassCast);
        }
        assert(caughtCast);
    }

    return 0;
}
