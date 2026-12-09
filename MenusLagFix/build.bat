@echo off
if not exist build mkdir build
llvm-dlltool -m i386:x86-64 -d build_support\kernel32.def -l build\kernel32.lib || exit /b 1
clang --target=x86_64-pc-windows-msvc -O2 -std=c++17 -ffreestanding -fno-exceptions -fno-rtti -fno-stack-protector -fno-builtin -Wall -Wextra -c src\MenusLagFix.cpp -o build\MenusLagFix.obj || exit /b 1
lld-link /dll /nodefaultlib /entry:DllMain /subsystem:windows /out:build\MenusLagFix.dll build\MenusLagFix.obj build\kernel32.lib /opt:ref || exit /b 1
