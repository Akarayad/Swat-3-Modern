#!/bin/sh
# Builds dsound.dll. Override the compiler with ZIG, e.g. ZIG="python -m ziglang"
cd "$(dirname "$0")" && ${ZIG:-zig} cc -target x86-windows-gnu -O2 -shared -s -Wall -Wno-unused-function -o dsound.dll src/*.c dsound.def -lgdi32 -luser32 -Wl,--subsystem,windows
