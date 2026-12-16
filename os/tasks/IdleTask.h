#pragma once
#include "Task.h"

class IdleTask : public Task {
public:
  using Task::Task;
  void Routine() override 
  {
    while (true)
    {
        asm volatile("wfi");
    }
  }
};