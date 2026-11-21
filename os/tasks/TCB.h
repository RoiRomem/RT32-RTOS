#pragma once
#include <cstdint>

enum class TaskState : uint8_t {
    Dormant,
    Ready,
    Running,
    Blocked,
    Suspended,
};

struct TCB {
    uint32_t* stackPointer; // saved PSP (top of task stack)
    uint32_t* stackBase;    // base of task stack
    std::size_t stackWords = 0;
    uint8_t priority = 0;
    uint32_t wakeTick = 0;
    TaskState state = TaskState::Dormant;
    TCB* next = nullptr;
    TCB* prev = nullptr;
};