#!/usr/bin/env bash
set -e

# Collect all Assembly and C++ source files
ASM_OS_SOURCES=$(find os -name "*.s")
CPP_OS_SOURCES=$(find os -name "*.cpp")
CPP_APP_SOURCES=$(find app -name "*.cpp")

if [ -z "$ASM_OS_SOURCES" ] && [ -z "$CPP_OS_SOURCES" ]; then
    echo "❌ No .s or .cpp files found in os directory!"
    exit 1
fi

if [ -z "$CPP_APP_SOURCES" ]; then
    echo "❌ No user code found in app directory!"
    exit 1
fi

mkdir -p build

echo "🔨 Compiling bare-metal targets..." 

arm-none-eabi-g++ \
    -mcpu=cortex-m4 \
    -mthumb \
    -O0 -g \
    -ffreestanding \
    -nostartfiles \
    --specs=nosys.specs \
    -fno-exceptions \
    -fno-rtti \
    -fno-threadsafe-statics \
    -I. \
    -Ios \
    -T linker.ld \
    $ASM_OS_SOURCES $CPP_OS_SOURCES $CPP_APP_SOURCES \
    -o build/firmware.elf

echo "✅ Generated build/firmware.elf"
echo "🚀 Spawning Renode..."

renode --disable-gui --console board.resc