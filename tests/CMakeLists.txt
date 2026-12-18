add_executable(vm_tests
    vm_tests.cpp
)
target_link_libraries(vm_tests PRIVATE vm_core vm_runtime vm_tools)
add_test(NAME vm_tests COMMAND vm_tests)
if(MSVC)
    target_compile_options(vm_tests PRIVATE /UNDEBUG)
else()
    target_compile_options(vm_tests PRIVATE -UNDEBUG)
endif()

foreach(test_name test_functions test_assembler test_disassembler test_tracer test_verifier test_debugger test_profiler test_stackmaps test_heap test_objects test_gc test_calculator)
    add_executable(${test_name}
        unit/${test_name}.cpp
    )
    target_compile_definitions(${test_name} PRIVATE SOURCE_DIR="${CMAKE_SOURCE_DIR}")
    target_link_libraries(${test_name} PRIVATE vm_core vm_runtime vm_tools)
    if(MSVC)
        target_compile_options(${test_name} PRIVATE /UNDEBUG)
    else()
        target_compile_options(${test_name} PRIVATE -UNDEBUG)
    endif()
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

add_test(NAME benchmark_smoke
    COMMAND vm_bench 1 "${CMAKE_BINARY_DIR}/benchmark-smoke")
