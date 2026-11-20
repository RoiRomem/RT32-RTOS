#pragma once

struct TCB;

// empty placeholder for a future implementation of a bitmapped priority array, which will be used to manage tasks based on their priority levels. This data structure will allow for efficient task scheduling and selection of the next task to run based on priority.
class BitmappedPriorityArray {
    public:
    BitmappedPriorityArray() = default;
    void addTask(const TCB& task);
    TCB* pickNextTCB() const;
};