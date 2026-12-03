/*
 * Copyright 2026 Google LLC
 * SPDX-License-Identifier: MIT
 */

/*
 * Memory Win32 handle wrappers.
 */

#ifndef _OS_MEMORY_H_
#error "Must not be included directly. Include os_memory.h instead"
#endif

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Imports memory from a Win32 file mapping handle or object name.
 */
bool
os_import_memory_win32(void *handle, const void *name, void **ptr,
                       uint64_t *size, void **out_handle);

/**
 * Return memory backed by a Win32 file mapping on given byte alignment.
 */
void *
os_malloc_aligned_win32(uint64_t size, uint64_t alignment, void **handle,
                        const void *attributes, const void *name,
                        bool *already_exists);

/**
 * Free memory mapping returned by os_malloc_aligned_win32() or
 * os_import_memory_win32().
 */
void
os_free_win32(void *ptr);

/**
 * Duplicate a Win32 handle within the current process.
 */
void *
os_dup_handle_win32(void *handle);

/**
 * Close a Win32 handle.
 */
void
os_close_handle_win32(void *handle);

#ifdef __cplusplus
}
#endif
