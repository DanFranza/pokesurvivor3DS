#pragma once
#include <stdint.h>
// Flag bits 13..15, kind 8..9, argument 0..7 and bit 10 (ninth bit).
inline uint16_t coopCardCommand(int kind, int arg) { return (uint16_t)(0x8000 | ((kind & 3) << 8) | (arg & 255) | ((arg & 256) << 2)); }
inline int coopCardArg(uint16_t cmd) { return (cmd & 255) | ((cmd >> 2) & 256); }
