#pragma once
#include "TCB.h"

class PriorityBitmap {
public:    
    static constexpr uint8_t PRIORITY_COUNT = 32;

    void init();

    bool insertReady(TCB* task);
    bool removeReady(TCB* task);
    TCB* findHighest();
private:
    uint32_t bitmap_ = 0;

    TCB* readyLists_[PRIORITY_COUNT]{};

    void setBit(uint8_t priority);
    void clearBit(uint8_t priority);
};