/*
 * Copyright 2026 Google LLC
 * SPDX-License-Identifier: MIT
 */

/*
 * Memory Win32 handle wrappers.
 */

#include <stdint.h>
#include "detect_os.h"

#if DETECT_OS_WINDOWS

#include <assert.h>
#include <windows.h>

#include "os_memory.h"
#include "u_math.h"
#include "u_overflow.h"

bool
os_import_memory_win32(void *handle, const void *name, void **ptr,
                       uint64_t *size, void **out_handle)
{
   HANDLE h = NULL;
   const wchar_t *wname = (const wchar_t *)name;

   if (wname && wname[0]) {
      h = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, wname);
   } else if (handle && handle != INVALID_HANDLE_VALUE) {
      if (!DuplicateHandle(GetCurrentProcess(), (HANDLE)handle,
                           GetCurrentProcess(), &h,
                           0, FALSE, DUPLICATE_SAME_ACCESS)) {
         h = NULL;
      }
   }

   if (!h)
      return false;

   void *map = MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, 0);
   if (!map) {
      CloseHandle(h);
      return false;
   }

   MEMORY_BASIC_INFORMATION mbi;
   if (!VirtualQuery(map, &mbi, sizeof(mbi))) {
      UnmapViewOfFile(map);
      CloseHandle(h);
      return false;
   }

   *ptr = map;
   *size = mbi.RegionSize;
   if (out_handle)
      *out_handle = h;
   else
      CloseHandle(h);
   return true;
}

void *
os_malloc_aligned_win32(uint64_t size, uint64_t alignment, void **handle,
                        const void *attributes, const void *name,
                        bool *already_exists)
{
   uint64_t alloc_size;

   *handle = NULL;
   if (already_exists)
      *already_exists = false;

   alignment = MAX2(alignment, 1);
   assert(util_is_power_of_two_or_zero64(alignment));

   /* MapViewOfFile at offset 0 guarantees alignment up to
    * dwAllocationGranularity (typically 64 KiB).
    */
   SYSTEM_INFO si;
   GetSystemInfo(&si);
   if (alignment > si.dwAllocationGranularity)
      return NULL;

   if (util_add_overflow(uint64_t, size, alignment - 1, &alloc_size))
      return NULL;

   alloc_size &= ~(alignment - 1);
   alloc_size = MAX2(alloc_size, alignment);
#if SIZE_MAX < UINT64_MAX
   if (alloc_size > SIZE_MAX)
      return NULL;
#endif

   const wchar_t *wname = (const wchar_t *)name;
   if (wname && !wname[0])
      wname = NULL;

   HANDLE h = CreateFileMappingW(INVALID_HANDLE_VALUE,
                                 (LPSECURITY_ATTRIBUTES)attributes,
                                 PAGE_READWRITE,
                                 (DWORD)(alloc_size >> 32),
                                 (DWORD)(alloc_size & 0xffffffff),
                                 wname);
   if (!h) {
      /* If wname collides with a non-file-mapping kernel object (e.g. event,
       * mutex, or semaphore) or an invalid/inaccessible object name, Win32
       * fails with NULL and sets ERROR_INVALID_HANDLE / ERROR_ACCESS_DENIED.
       */
      if (wname && already_exists) {
         DWORD err = GetLastError();
         if (err == ERROR_ALREADY_EXISTS || err == ERROR_INVALID_HANDLE ||
             err == ERROR_ACCESS_DENIED || err == ERROR_INVALID_NAME ||
             err == ERROR_PATH_NOT_FOUND || err == ERROR_BAD_PATHNAME)
            *already_exists = true;
      }
      return NULL;
   }

   if (wname && GetLastError() == ERROR_ALREADY_EXISTS) {
      CloseHandle(h);
      if (already_exists)
         *already_exists = true;
      return NULL;
   }

   void *ptr = MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, (SIZE_T)alloc_size);
   if (!ptr) {
      CloseHandle(h);
      return NULL;
   }

   assert(((uintptr_t)ptr & (alignment - 1)) == 0);
   *handle = h;
   return ptr;
}

void
os_free_win32(void *ptr)
{
   if (ptr)
      UnmapViewOfFile(ptr);
}

void *
os_dup_handle_win32(void *handle)
{
   if (!handle || handle == INVALID_HANDLE_VALUE)
      return NULL;

   HANDLE dup = NULL;
   if (!DuplicateHandle(GetCurrentProcess(), (HANDLE)handle,
                        GetCurrentProcess(), &dup,
                        0, FALSE, DUPLICATE_SAME_ACCESS)) {
      return NULL;
   }

   return dup;
}

void
os_close_handle_win32(void *handle)
{
   if (handle && handle != INVALID_HANDLE_VALUE)
      CloseHandle((HANDLE)handle);
}

#endif
