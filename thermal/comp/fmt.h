#ifndef FMT_H
#define FMT_H
#include <stddef.h>
#include <stdint.h>
/* Tiny bounded formatters. They replace snprintf/printf: newlib-nano printf
 * needs a large stack and no float support is linked. All return the new
 * write position and never write past `cap`. */
size_t Fmt_Str (char *dst, size_t cap, size_t pos, const char *s);
size_t Fmt_Char(char *dst, size_t cap, size_t pos, char c);
size_t Fmt_U32 (char *dst, size_t cap, size_t pos, uint32_t v);
size_t Fmt_Deci(char *dst, size_t cap, size_t pos, int32_t tenths);  /* "26.1" */
#endif
