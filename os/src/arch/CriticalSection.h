#pragma once
#include <cstdint>


// a simple RAII guard for critical sections for, this is for stack only use
class CriticalGuard {
public:
    CriticalGuard() : id_(CriticalSection::enterCritical()) {}
    CriticalGuard(CriticalSectionId id) : id_(id) {}
    ~CriticalGuard() {
        CriticalSection::exitCritical(id_);
    }
private:
    CriticalSectionId id_;
};