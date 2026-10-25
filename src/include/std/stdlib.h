#ifndef KSTDDEF_H
#define KSTDDEF_H

#include <stddef.h>

/* --- Speicher- & String-Builtins (GCC & Clang kompatibel) --- */
#define memcpy(dest, src, n)      __builtin_memcpy(dest, src, n)
extern void* memset(void* dest, int val, size_t count);
#define memcmp(ptr1, ptr2, n)     __builtin_memcmp(ptr1, ptr2, n)
#define memmove(dest, src, n)     __builtin_memmove(dest, src, n)
#define memchr(ptr, val, n)       __builtin_memchr(ptr, val, n)

#define strlen(str)               __builtin_strlen(str)
#define strcpy(dest, src)         __builtin_strcpy(dest, src)
#define strncpy(dest, src, n)     __builtin_strncpy(dest, src, n)
#define strcmp(str1, str2)        __builtin_strcmp(str1, str2)
#define strpbrk(str, accept)      __builtin_strpbrk(str, accept)
#define strrchr(str, ch)          __builtin_strrchr(str, ch)
#define strstr(str, substr)       __builtin_strstr(str, substr)
#define strchr(str, ch)           __builtin_strchr(str, ch)

/* --- Bit-Scans & Optimierungs-Hints --- */
#define clz(x)                    __builtin_clz(x)
#define ctz(x)                    __builtin_ctz(x)
#define ctzl(x)                   __builtin_ctzl(x)
#define clzl(x)                   __builtin_clzl(x)
#define clzll(x)                  __builtin_clzll(x)
#define ctzll(x)                  __builtin_ctzll(x)

/* --- Stack & Pointer Management --- */
#define kalloca(size)                      __builtin_alloca(size)
#define kalloca_uninit(size)               __builtin_alloca_uninitialized(size)
#define get_frame_address(level)           __builtin_frame_address(level)
#define get_return_address(level)          __builtin_return_address(level)
#define extract_return_addr(addr)          __builtin_extract_return_addr(addr)
#define extend_pointer(ptr)                __builtin_extend_pointer(ptr)

/* --- Compiler-Optimierung & Kontrollfluss --- */
#define is_constant(exp)                   __builtin_constant_p(exp)
#define is_constant_eval()                 __builtin_is_constant_evaluated()
#define likely(exp)                        __builtin_expect(!!(exp), 1)
#define unlikely(exp)                      __builtin_expect(!!(exp), 0)
#define unreachable()                      __builtin_unreachable()
#define prefetch(addr, rw, locality)       __builtin_prefetch(addr, rw, locality)
#define trap()                             __builtin_trap()

/* --- Type & Memory Safety --- */
#define addressof(x)                       __builtin_addressof(x)
#define launder_ptr(ptr)                   __builtin_launder(ptr)
#define object_size(ptr, type)             __builtin_object_size(ptr, type)

/* --- Variadische Funktionen (va_list) --- */
#define va_start(ap, param)                __builtin_va_start(ap, param)
#define va_copy(dest, src)                 __builtin_va_copy(dest, src)
#define va_end(ap)                         __builtin_va_end(ap)

/* --- System, Threads & Exceptions --- */
#define get_thread_pointer()               __builtin_thread_pointer()
#define eh_return_regno(idx)               __builtin_eh_return_data_regno(idx)

#endif