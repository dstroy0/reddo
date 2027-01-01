// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// web_platform.c: the body of the system for a module of WebAssembly in a browser. It has the calls that the pool and
// the engine take, and no other call (platform_internal.h, platform.h, embed_turnstile.h).
//
// The memory of the module grows for the pool, and the browser gives each new page with its bytes at 0. A module has
// one thread, and thus a wait returns at once. The files are those that the page holds (web_files.h). The
// script gives the clock and the console, the two calls that the module imports
#include "base/job_ring/job_ring.h"
#include "platform/platform.h"
#include "platform/platform_internal.h"
#include "web_files.h"

// a page of the memory of WebAssembly, and the answer of a growth that the browser refuses
#define WEB_PAGE_BYTES 65536u
#define WEB_PAGES_REFUSED 0xffffffffu
#define WEB_NANOSECONDS 1000000.0
#define WEB_HALF_BITS 32u
#define WEB_HALF 0xffffffffULL

#define WEB_IMPORT(name_) __attribute__((import_module("page"), import_name(name_)))

// the milliseconds of the clock of the page, and the `length` bytes at `text` put on its console
WEB_IMPORT("clock") extern double web_clock(void);
WEB_IMPORT("said") extern void web_said(const char *text, unsigned int length);

embed_word embed_clock_ns(void)
{
    // the clock of a page stays far inside 64 bits, and the word takes the nanoseconds modulo its width
    return (embed_word)(embed_u64)(web_clock() * WEB_NANOSECONDS);
}

int embed_word_wait(const EmbedWordWaitCfg *args)
{
    return EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = args->word) != args->old_value;
}

void embed_word_wake(const EmbedWordWakeCfg *args)
{
    (void)args;
}

unsigned long long platform_page_bytes(void)
{
    return WEB_PAGE_BYTES;
}

void *platform_pages_mapped(unsigned long long bytes)
{
    if ((bytes == 0ULL) || (bytes > WEB_HALF))
    {
        return EMBED_NULL;
    }
    // the count of the pages is below 65537, as checked
    const embed_word pages = (embed_word)((bytes + WEB_PAGE_BYTES - 1ULL) / WEB_PAGE_BYTES);
    const embed_word first = __builtin_wasm_memory_grow(0, pages);
    // Explicit cast takes the first new page as its address
    return (first == WEB_PAGES_REFUSED) ? EMBED_NULL : (void *)(embed_address)(first * WEB_PAGE_BYTES);
}

void platform_pages_released(void *at, unsigned long long bytes)
{
    // the memory of a module does not get smaller, and the pages go with the page of the browser
    (void)at;
    (void)bytes;
}

void platform_pages_discarded(void *at, unsigned long long bytes)
{
    (void)at;
    (void)bytes;
}

PLATFORM_NORETURN void platform_process_exited(int code)
{
    (void)code;
    __builtin_trap();
}

unsigned int platform_processors(void)
{
    return 1u;
}

embed_word platform_thread_id(void)
{
    return 1u;
}

void platform_thread_yield(void)
{
}

int platform_thread_let_go(PlatformThread *thread)
{
    (void)thread;
    return 0;
}

void platform_stack_put(VerbaLinea *line)
{
    (void)line;
}

int platform_terminal_is(int errors)
{
    (void)errors;
    return 0;
}

void platform_terminal_write(int errors, const char *text, unsigned long long length)
{
    (void)errors;
    // a text in the memory of the module is under 4 GiB
    web_said(text, (unsigned int)length);
}

void job_ring_run(JobRing *ring, void (*run)(void *context), void *context)
{
    // the one thread of a module has no other job before this one
    (void)ring;
    run(context);
}

int platform_file_size(const char *path, unsigned long long *bytes)
{
    const WebFile *const file = EMBED_CALL(web_files.found, WebFilesCfg, .path = path);
    *bytes = (file != EMBED_NULL) ? file->size : 0ULL;
    return file != EMBED_NULL;
}

int platform_file_modified(const char *path, unsigned long long *microseconds)
{
    // a file of a page does not change
    *microseconds = 0ULL;
    return EMBED_CALL(web_files.found, WebFilesCfg, .path = path) != EMBED_NULL;
}

int platform_file_read(const char *path, void *out, unsigned long long capacity, unsigned long long *bytes)
{
    const WebFile *const file = EMBED_CALL(web_files.found, WebFilesCfg, .path = path);
    *bytes = 0ULL;
    if ((file == EMBED_NULL) || (file->size > capacity))
    {
        return 0;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out, .src = file->bytes, .bytes = file->size);
    *bytes = file->size;
    return 1;
}

// a page has no program in a folder, and the catalogs of its messages are those of the module alone
embed_word platform_program_path(char *path, embed_word room)
{
    (void)path;
    (void)room;
    return 0u;
}

const unsigned char *platform_file_mapped(const char *path, unsigned long long *size)
{
    (void)path;
    *size = 0ULL;
    return EMBED_NULL;
}

void platform_file_unmapped(const unsigned char *bytes, unsigned long long size)
{
    (void)bytes;
    (void)size;
}

int platform_folder_listed(const char *path, PlatformFolderEntry each, void *context)
{
    return EMBED_CALL(web_files.listed, WebFilesCfg, .path = path, .each = each, .context = context);
}

// the two halves of a number of 128 bits, the low one first, as the memory of WebAssembly has them
typedef union {
    __int128 whole;
    embed_u64 half[2];
} WebWide;

// The product of two numbers of 128 bits, which the compiler calls by this name. WebAssembly has no product wider than
// 64 bits. The low halves multiply in parts of 32 bits, as a product of 128 bits here would call this function again
__int128 __multi3(__int128 left, __int128 right);
__int128 __multi3(__int128 left, __int128 right)
{
    const WebWide one = {.whole = left};
    const WebWide other = {.whole = right};
    const embed_u64 one_low = one.half[0] & WEB_HALF;
    const embed_u64 one_high = one.half[0] >> WEB_HALF_BITS;
    const embed_u64 other_low = other.half[0] & WEB_HALF;
    const embed_u64 other_high = other.half[0] >> WEB_HALF_BITS;
    const embed_u64 low = one_low * other_low;
    // each sum has a product below 2^64 - 2^33 and a part below 2^32, and thus fits 64 bits
    const embed_u64 middle = (one_high * other_low) + (low >> WEB_HALF_BITS);
    const embed_u64 cross = (one_low * other_high) + (middle & WEB_HALF);
    WebWide product;
    product.half[0] = (cross << WEB_HALF_BITS) | (low & WEB_HALF);
    product.half[1] = (one_high * other_high) + (middle >> WEB_HALF_BITS) + (cross >> WEB_HALF_BITS) +
                      (one.half[0] * other.half[1]) + (one.half[1] * other.half[0]);
    return product.whole;
}
