#pragma once
#include <cstdint>
extern "C" {
    void hardfault_print_c(uint32_t *stack_frame);
}