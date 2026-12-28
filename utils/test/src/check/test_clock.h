// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// test_clock.h: the moment that the modules of the window read under the checks. A check gives it, or the clock of the
// machine does at TEST_CLOCK_MACHINE. checks.sh compiles the clock_milliseconds of the modules as
// test_clock_milliseconds
#ifndef TEST_CLOCK_H
#define TEST_CLOCK_H

#define TEST_CLOCK_MACHINE (~0ULL)

// the moment in milliseconds that the modules read from now on, or TEST_CLOCK_MACHINE for the machine's clock
void test_clock_set(unsigned long long ms);

// the moment that the last call of test_clock_set gave
unsigned long long test_clock_given(void);

#endif
