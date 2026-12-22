#!/usr/bin/env bash
set -euo pipefail

CPU_FLAGS=(
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=soft
    -O0
    -g
    -ffreestanding
    -nostartfiles
    --specs=nosys.specs
    -fno-exceptions
    -fno-rtti
    -fno-threadsafe-statics
    -fno-use-cxa-atexit
)

OS_INC_FLAGS=(
    -I.
    -Ios
    -Ios/include
    -Ios/src
)

APP_INC_FLAGS=(
    -Ibuild/dist/include
)

mapfile -t ASM_OS_SOURCES < <(find os -name "*.s" | sort)
mapfile -t CPP_OS_SOURCES < <(find os -name "*.cpp" | sort)
mapfile -t CPP_APP_SOURCES < <(find app -name "*.cpp" | sort)

if [ "${#ASM_OS_SOURCES[@]}" -eq 0 ] && [ "${#CPP_OS_SOURCES[@]}" -eq 0 ]; then
    echo "❌ No .s or .cpp files found in os directory!"
    exit 1
fi

if [ "${#CPP_APP_SOURCES[@]}" -eq 0 ]; then
    echo "❌ No user code found in app directory!"
    exit 1
fi

rm -rf build/os build/app build/dist
rm -f build/rt32.a build/firmware.elf
mkdir -p build/os build/app build/dist/include

# Stage public headers only (keeps os/src internals out of app's include path)
cp -r os/include/rtos build/dist/include/
if [ -f os/include/rtos.h ]; then
    cp os/include/rtos.h build/dist/include/
fi

echo "🔨 Building rt32.a..."
OS_OBJS=()

for s in "${ASM_OS_SOURCES[@]}"; do
    obj="build/os/$(echo "$s" | tr '/.' '__').o"
    arm-none-eabi-gcc "${CPU_FLAGS[@]}" "${OS_INC_FLAGS[@]}" -x assembler-with-cpp -c "$s" -o "$obj"
    OS_OBJS+=("$obj")
done

for cpp in "${CPP_OS_SOURCES[@]}"; do
    obj="build/os/$(echo "$cpp" | tr '/.' '__').o"
    arm-none-eabi-g++ "${CPU_FLAGS[@]}" "${OS_INC_FLAGS[@]}" -c "$cpp" -o "$obj"
    OS_OBJS+=("$obj")
done

arm-none-eabi-ar rcs build/rt32.a "${OS_OBJS[@]}"

echo "🔨 Compiling app against rtos headers..."
APP_OBJS=()
for cpp in "${CPP_APP_SOURCES[@]}"; do
    obj="build/app/$(echo "$cpp" | tr '/.' '__').o"
    arm-none-eabi-g++ "${CPU_FLAGS[@]}" "${APP_INC_FLAGS[@]}" -c "$cpp" -o "$obj"
    APP_OBJS+=("$obj")
done

echo "🔗 Linking build/firmware.elf..."
arm-none-eabi-g++ \
    "${CPU_FLAGS[@]}" \
    -T linker.ld \
    "${APP_OBJS[@]}" \
    -Wl,--whole-archive build/rt32.a -Wl,--no-whole-archive \
    -lc -lgcc \
    -o build/firmware.elf

echo "✅ Generated build/rt32.a and build/firmware.elf"
echo "🚀 Spawning Renode..."

renode --disable-gui --console board.resc