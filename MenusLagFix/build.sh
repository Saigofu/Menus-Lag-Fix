#!/bin/sh
set -e
mkdir -p build
llvm-dlltool -m i386:x86-64 -d build_support/kernel32.def -l build/kernel32.lib
clang --target=x86_64-pc-windows-msvc -O2 -std=c++17 -ffreestanding -fno-exceptions -fno-rtti -fno-stack-protector -fno-builtin -Wall -Wextra -c src/MenusLagFix.cpp -o build/MenusLagFix.obj
lld-link /dll /nodefaultlib /entry:DllMain /subsystem:windows /out:build/MenusLagFix.dll build/MenusLagFix.obj build/kernel32.lib /opt:ref
