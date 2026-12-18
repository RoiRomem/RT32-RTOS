#include "../../include/rtos/sync.h"

rtos::CriticalGuard::CriticalGuard() {
    id_ = unsafe::CriticalSection::enterCritical();
}

rtos::CriticalGuard::~CriticalGuard() {
    unsafe::CriticalSection::exitCritical(id_);
}