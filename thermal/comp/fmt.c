#include "fmt.h"

size_t Fmt_Char(char *dst, size_t cap, size_t pos, char c)
{
    if (pos < cap) dst[pos] = c;
    return pos < cap ? pos + 1U : pos;
}

size_t Fmt_Str(char *dst, size_t cap, size_t pos, const char *s)
{
    while (*s != '\0') pos = Fmt_Char(dst, cap, pos, *s++);
    return pos;
}

size_t Fmt_U32(char *dst, size_t cap, size_t pos, uint32_t v)
{
    char tmp[10]; unsigned n = 0;
    do { tmp[n++] = (char)('0' + v % 10U); v /= 10U; } while (v != 0U);
    while (n != 0U) pos = Fmt_Char(dst, cap, pos, tmp[--n]);
    return pos;
}

size_t Fmt_Deci(char *dst, size_t cap, size_t pos, int32_t tenths)
{
    if (tenths < 0) { pos = Fmt_Char(dst, cap, pos, '-'); tenths = -tenths; }
    pos = Fmt_U32(dst, cap, pos, (uint32_t)tenths / 10U);
    pos = Fmt_Char(dst, cap, pos, '.');
    return Fmt_Char(dst, cap, pos, (char)('0' + (uint32_t)tenths % 10U));
}
