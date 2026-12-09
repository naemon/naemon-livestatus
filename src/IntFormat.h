// Copyright (c) 2026 Naemon team - license: GPL-2.0
// This file is part of the naemon project: https://www.naemon.io
// See LICENSE file in the project root for details.

#ifndef IntFormat_h
#define IntFormat_h

#include "NumberFormat.h"

// Writes the decimal digits of value, and a '-' prefix for negative values.
// The last digit is written at *(end-1), so the result is the range
// [returned, end).  No terminator is written: end must point one past the end
// of the buffer, and callers use the returned pointer together with end (or
// the length end - returned) instead of a C string.
// Returns a pointer to the first digit, or to the '-' if the value is negative.
static inline char *formatIntegerBackward(char *end, int64_t value){
    if (value < 0) {
        // INT64_MIN cannot be negated, because its magnitude (absolute value) does not fit in an int64_t;
        // trick: add one in int64 (does not overflow for INT64_MIN), negate, then and add 1 again in uint64_t (does not overflow for INT64_MIN again)
        // this produces the right magnitude (absolute value) for negative int64_t numbers, in the uint64_t domain
        // then you can use formatUnsignedBackward
        char *p = formatUnsignedBackward(end, ((uint64_t)(-(value + 1))) + 1);
        *--p = '-';
        return p;
    }

    return formatUnsignedBackward(end, (uint64_t)value);
}

#endif
