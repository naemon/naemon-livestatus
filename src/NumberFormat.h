// Copyright (c) 2026 Naemon team - license: GPL-2.0
// This file is part of the naemon project: https://www.naemon.io
// See LICENSE file in the project root for details.

#ifndef NumberFormat_h
#define NumberFormat_h

#include <cstdint>
#include <stdint.h>

// snprintf() spends time parsing its format and its variadic arguments, and
// setting up the call, which can be avoided for plain decimal conversions.

// Writes the decimal digits of value with the last (smallest) digit at *(end-1).
// The result is the range [returned, end); no terminator is written, so end
// must point one past the end of the buffer and callers use the returned
// pointer together with end (or the length end - returned) instead of a C
// string.
// Returns a pointer to the first digit.
static inline char *formatUnsignedBackward(char *end, uint64_t value)
{
    do {
        *--end = (char)('0' + (value % 10));
        value /= 10;
    } while (value);
    return end;
}

#endif
