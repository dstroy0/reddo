// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// web_pool.c: the pool of the platform for the module of a page. The word of the module has 64 bits, as a pool of a
// word of 32 bits holds 8 MiB at most. An address has 32 bits.
//
// The report of a take that the pool refuses reads the bytes that each owner holds through a word of the width of an
// address. That is the low half of the count here, which holds the whole count, as a pool of a page is under 4 GiB.
// The compiler warns of the two widths, and this source turns that one warning off
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wincompatible-pointer-types"
#include "platform/platform_pool.c"
#pragma clang diagnostic pop
