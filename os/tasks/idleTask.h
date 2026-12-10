#pragma once

#include "Task.h"
#include "systemConstants.h"

class IdleTask : public Task {
public:
  using Task::Task;
  void Routine() override 
  {
    while (1)
    {
        __asm__ volatile("wfi");
    }
  }
};