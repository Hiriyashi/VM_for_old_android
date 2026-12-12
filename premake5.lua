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
    files { "src/runtime/**.hpp", "src/runtime/**.cpp" }
    includedirs { "src" }

project "vm_core"
    kind "StaticLib"
    location "build"
    files { "src/core/**.hpp", "src/core/**.cpp" }
    includedirs { "src" }
    links { "vm_runtime" }

project "vm_tools"
    kind "StaticLib"
    location "build"
    files { "src/tools/**.hpp", "src/tools/**.cpp" }
    includedirs { "src" }

project "vm_exec"
    kind "ConsoleApp"
    location "build"
    files { "src/main.cpp" }
    includedirs { "src" }
    links { "vm_core", "vm_tools", "vm_runtime" }
