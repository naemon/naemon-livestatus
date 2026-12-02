// Copyright (c) 2025 Naemon team - license: GPL-2.0
// This file is part of the naemon project: https://www.naemon.io
// See LICENSE file in the project root for details.

#include "opids.h"
#include "logger.h"

const char *op_names_plus_8[] = {
    "", "", ">=", "<=", "!~~", "!=~", "!~", "!=",
    "(invalid)", "=", "~", "=~", "~~", ">", "<"
};

void log_unsupported_op(int opid, const char *what)
{
    logger(LG_INFO, "Sorry, Operator %s for %s not implemented.", op_names_plus_8[8 + opid], what);
}
