# RT32-rtos

`RT32-rtos` is a lightweight, freestanding C++ real-time operating system targeting ARM Cortex-M4 microcontrollers (configured for STM32F4 and tested under Renode emulation).

## Development Conventions & Rules

### 1. Public API Declarations (`os/include/rtos/`) & Header Isolation
- **All User-Accessible Declarations Live in `os/include/rtos/`**: Any OS symbol, class, function, or type intended to be used by application code (`app/`) must be declared in a header inside `os/include/rtos/` (e.g., `tasks.h`, `sync.h`, `memory.h`, `util.h`), with its implementation placed under `os/src/`.
- **Build-Enforced Separation**: `build_and_run.sh` stages only `os/include/rtos` into `build/dist/include/` and compiles `app/` solely against `-Ibuild/dist/include`, keeping `os/src/` completely out of the application's include path.
- **No `os/src/` Includes in Public Headers**: Headers in `os/include/rtos/` must never `#include` anything from `os/src/`, because internal headers are not copied into `build/dist/include/` and will break application compilation. If a public class holds an internal type by value (such as `Task` holding `MemPool`), that type's declaration must also live in `os/include/rtos/` (inside `rtos::unsafe`).
- **Kernel-Only Code Stays in `os/src/`**: Internal definitions, hardware constants, and low-level helpers (such as `system.h`, `systemConstants.h`, and `hardfaultdebug.h`) belong strictly in `os/src/`. Application code must include public headers via `<rtos/...>` and must never bypass header isolation using relative paths into `os/src/`.

### 2. `rtos::unsafe` Namespace
- Low-level kernel primitives that must be visible in `os/include/rtos/` for layout or header-dependency reasons (`TCB`, `MemPool`, `CriticalSection`, `PriorityBitmap`, `IdleTask`) are placed in `rtos::unsafe`.
- Application code must not access `rtos::unsafe` directly; always use the safe public wrappers instead:
  - Use `rtos::CriticalGuard` instead of `rtos::unsafe::CriticalSection`.
  - Use `rtos::Task` (`alloc`/`free`) or `rtos::alloc`/`rtos::free` instead of `rtos::unsafe::MemPool`.

### 3. Freestanding C++ Constraints
All kernel and application code is compiled without a hosted C++ runtime (`-ffreestanding -nostartfiles --specs=nosys.specs`). The following features are disabled and must not be used:
- C++ exceptions (`-fno-exceptions`)
- RTTI / `dynamic_cast` / `typeid` (`-fno-rtti`)
- Thread-safe local static initialization (`-fno-threadsafe-statics`)
- Standard heap allocation (`new` / `malloc`) in kernel code—all kernel structures and pools use static or caller-provided storage.

### 4. Boot Sequence & Entry Point
- User applications must implement `int rtos_app_main()` rather than `main()`.
- `Reset_Handler` (`startup.s`) handles `.data` relocation, `.bss` zeroing, and `0xDEADBEEF` stack watermarking before calling `kernel_boot()` (`system.cpp`), which runs global C++ constructors (`__libc_init_array`), initializes the global memory pool, and invokes `rtos_app_main()`.

### 5. Critical Sections & Concurrency
- Always use stack-scoped RAII locking via `rtos::CriticalGuard` when modifying shared kernel state (e.g., `TaskManager`, memory pools).
- Do not call `CriticalSection::enterCritical()` / `exitCritical()` manually unless implementing core primitives where RAII scoping is not possible.
- Critical sections are nestable; interrupts (`PRIMASK`) are only restored when the outermost guard exits.

### 6. Architecture & Scheduler ABI Rules
- **TCB Layout**: `TCB::stackPointer` must remain the first member (`offsetof(TCB, stackPointer) == 0`). `PendSV_Handler` (`pendsv.s`) and `contextSwitch.s` rely on this fixed offset, enforced by a `static_assert` in `TaskManager.cpp`.
- **Stack Separation & Alignment**:
  - Kernel boot and interrupt/exception handlers run on **MSP**.
  - Tasks run in Thread mode using **PSP** (`EXC_RETURN = 0xFFFFFFFD`).
  - Task stacks and exception stack frames must maintain **8-byte alignment** per ARM AAPCS requirements.
- **Priority Numbering**: Lower numerical value means higher priority (`0` is highest; `31` is reserved for `TaskManager::IDLE_PRIORITY`).

### 7. Naming & Code Style
- **Types (`class` / `struct` / `enum class`)**: `PascalCase` (e.g., `TaskManager`, `PriorityBitmap`, `TaskState`).
- **Functions & Methods**: `camelCase` (e.g., `registerTask`, `insertReady`, `initStack`), except C/assembly ABI symbols (`kernel_boot`, `rtos_app_main`, `get_next_tcb`, `task_trampoline`, `PendSV_Handler`).
- **Private Member Variables**: Trailing underscore (`taskCount_`, `bitmap_`, `tcb_`, `id_`).
- **Constants**: `UPPER_SNAKE_CASE` (`MAX_TASKS`, `IDLE_PRIORITY`, `GLOBAL_MEMPOOL_BLOCK_SIZE`).
- **C/Assembly Interop**: Functions shared between C++ and assembly must use `extern "C"` linkage to avoid name mangling.