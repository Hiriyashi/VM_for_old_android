#include "runtime/vm_state.hpp"

#include <stdexcept>

namespace vm {

std::int64_t& VmState::r(std::size_t index) {
    if (index >= kRegisterCount) {
        throw std::out_of_range("register index is out of range");
    }
    return registers[index];
}

const std::int64_t& VmState::r(std::size_t index) const {
    if (index >= kRegisterCount) {
        throw std::out_of_range("register index is out of range");
    }
    return registers[index];
}

}
