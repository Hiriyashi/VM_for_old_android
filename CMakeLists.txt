cmake_minimum_required(VERSION 3.15)
project(CustomVM VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(vm_runtime STATIC
    src/runtime/vm_state.cpp
    src/runtime/stack.cpp
    src/runtime/frame.cpp
    src/runtime/heap.cpp
    src/runtime/object_model.cpp
    src/runtime/gc.cpp
)
target_include_directories(vm_runtime PUBLIC include)

add_library(vm_core STATIC
    src/core/assembler.cpp
    src/core/disassembler.cpp
    src/core/error.cpp
    src/core/isa.cpp
    src/core/loader.cpp
    src/core/interpreter.cpp
    src/core/verifier.cpp
)
target_include_directories(vm_core PUBLIC include)
target_link_libraries(vm_core PUBLIC vm_runtime)

add_library(vm_tools STATIC
    src/tools/tracer.cpp
    src/tools/debugger.cpp
    src/tools/profiler.cpp
)
target_include_directories(vm_tools PUBLIC include)
target_link_libraries(vm_tools PUBLIC vm_core)

add_executable(vm_exec src/main.cpp)
target_link_libraries(vm_exec PRIVATE vm_core vm_tools)

add_executable(vm_bench bench/vm_bench.cpp)
target_link_libraries(vm_bench PRIVATE vm_core)
target_compile_definitions(vm_bench PRIVATE WVM_BUILD_TYPE="$<CONFIG>")

enable_testing()
add_subdirectory(tests)
