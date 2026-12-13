add_executable(vm_tests
    vm_tests.cpp
)
target_link_libraries(vm_tests PRIVATE vm_core vm_runtime vm_tools)
add_test(NAME vm_tests COMMAND vm_tests)

foreach(test_name test_functions test_assembler test_disassembler test_tracer test_verifier test_debugger test_profiler test_stackmaps test_heap test_objects test_gc)
    add_executable(${test_name}
        unit/${test_name}.cpp
    )
    target_compile_definitions(${test_name} PRIVATE SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    target_link_libraries(${test_name} PRIVATE vm_core vm_runtime vm_tools)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
