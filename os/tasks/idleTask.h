#pragma once

#include "Task.h"
#include "systemConstants.h"

class Idle : public Task {
public:
  using Task::Task;
  void Routine() override 
  {
    while (true)
    {

    }
  }
};