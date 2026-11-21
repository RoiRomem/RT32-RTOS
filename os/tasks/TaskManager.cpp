#include "TaskManager.h"

bool TaskManager::suspend(Task &task) { return {}; }
bool TaskManager::resume(Task &task) { return {}; }

bool TaskManager::isRegistered(const Task &task) const { 
    return task.taskId_ < MAX_TASKS && tasks_[task.taskId_] == &task;
}