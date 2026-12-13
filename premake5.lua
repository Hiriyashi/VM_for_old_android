workspace "CustomVM"
    configurations { "Debug", "Release" }
    language "C++"
    cppdialect "C++20"

    filter "configurations:Debug"
        defines { "DEBUG" }
        symbols "On"
    filter "configurations:Release"
        defines { "NDEBUG" }
        optimize "On"

project "vm_runtime"
    kind "StaticLib"
    location "build"
    files { "include/runtime/**.hpp", "src/runtime/**.cpp" }
    includedirs { "include" }

project "vm_core"
    kind "StaticLib"
    location "build"
    files { "include/core/**.hpp", "src/core/**.cpp" }
    includedirs { "include" }
    links { "vm_runtime" }

project "vm_tools"
    kind "StaticLib"
    location "build"
    files { "include/tools/**.hpp", "src/tools/**.cpp" }
    includedirs { "include" }
    links { "vm_core" }

project "vm_exec"
    kind "ConsoleApp"
    location "build"
    files { "src/main.cpp" }
    includedirs { "include" }
    links { "vm_core", "vm_tools", "vm_runtime" }

project "vm_tests"
    kind "ConsoleApp"
    location "build"
    files { "tests/vm_tests.cpp" }
    includedirs { "include" }
    links { "vm_core", "vm_tools", "vm_runtime" }
