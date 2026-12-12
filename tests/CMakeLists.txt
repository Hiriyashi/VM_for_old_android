add_executable(vm_tests
    vm_tests.cpp
)
target_link_libraries(vm_tests PRIVATE vm_core vm_runtime vm_tools)
add_test(NAME vm_tests COMMAND vm_tests)
