#pragma once
#include "Task.h"

class TaskManager {
public:
    TaskManager() = default;

    bool addTask(Task& task);

    void start();

    // called by SysTick
    void onTick();

    void yield();
};