#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include <stdint.h>

uint32_t xorshift32(uint32_t *state);

uint64_t xorshift64(uint64_t *state);

#endif
