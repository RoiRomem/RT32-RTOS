#include "criticalSection.h"

CriticalSectionId CriticalSection::enterCritical() 
{
    uint32_t prev = read_and_disable_irq();
    uint32_t id = ++_critical_id_counter;

    if (_critical_depth == 0) {
        _saved_primask = prev;
    }
    _critical_depth++;

    return id;
}

void CriticalSection::exitCritical(CriticalSectionId id) 
{
    (void)id;

    if (_critical_depth <= 0) {
        return;
    }

    _critical_depth--;

    if (_critical_depth == 0) {
        write_primask(_saved_primask);
    }
}