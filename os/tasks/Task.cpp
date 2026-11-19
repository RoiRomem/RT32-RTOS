#include "Task.h"

void *Task::alloc() {
    return memPool.allocate();
}

void Task::free(void *ptr) {
    memPool.free(ptr);
}