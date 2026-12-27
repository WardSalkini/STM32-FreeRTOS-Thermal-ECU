#include "cmd_parser.h"
#include <stddef.h>
#include <string.h>

static bool is_digit(char c) { return c >= '0' && c <= '9'; }

/* "[-]digits[.d]" -> tenths. Rejects empty, '+', "30.", "30.55", >5 digits. */
static ParseStatus parse_deci(const char *s, deci_t *out)
{
    bool neg = false;
    if (*s == '-') { neg = true; ++s; }
    if (!is_digit(*s)) return PARSE_BAD_ARG;
    int32_t whole = 0; unsigned digits = 0;
    while (is_digit(*s)) {
        if (++digits > 5U) return PARSE_BAD_ARG;
        whole = whole * 10 + (*s - '0');
        ++s;
    }
    int32_t frac = 0;
    if (*s == '.') {
        ++s;
        if (!is_digit(*s)) return PARSE_BAD_ARG;
        frac = *s - '0';
        ++s;
    }
    if (*s != '\0') return PARSE_BAD_ARG;
    deci_t v = whole * 10 + frac;
    *out = neg ? -v : v;
    return PARSE_OK;
}

static ParseStatus range_check(deci_t v)
{
    return (v < TH_TEMP_MIN_DECI || v > TH_TEMP_MAX_DECI) ? PARSE_RANGE : PARSE_OK;
}

static bool starts_with(const char *s, const char *kw, const char **rest)
{
    const size_t n = strlen(kw);
    if (strncmp(s, kw, n) != 0) return false;
    *rest = s + n;
    return true;
}

ParseStatus Cmd_Parse(const char *line, Command *out)
{
    const char *r;
    ParseStatus st;
    *out = (Command){ .id = CMD_NONE };

    if (starts_with(line, "RESET_FAULT", &r)) {
        if (*r != '\0') return PARSE_BAD_ARG;
        out->id = CMD_RESET_FAULT;
        return PARSE_OK;
    }
    if (starts_with(line, "INJECT_FAULT", &r)) {
        if (*r != '\0') return PARSE_BAD_ARG;
        out->id = CMD_INJECT_FAULT;
        return PARSE_OK;
    }
    bool is_low = starts_with(line, "SET_LOW", &r);
    if (is_low || starts_with(line, "SET_HIGH", &r)) {
        if (*r != ' ') return *r == '\0' ? PARSE_BAD_ARG : PARSE_UNKNOWN_CMD;
        if ((st = parse_deci(r + 1, &out->value)) != PARSE_OK) return st;
        if ((st = range_check(out->value)) != PARSE_OK) return st;
        out->id = is_low ? CMD_SET_LOW : CMD_SET_HIGH;
        return PARSE_OK;
    }
    if (starts_with(line, "SET_SIM_CH", &r)) {
        if (*r != ' ') return *r == '\0' ? PARSE_BAD_ARG : PARSE_UNKNOWN_CMD;
        ++r;
        if (!is_digit(*r) || r[1] != ' ') return PARSE_BAD_ARG;
        const uint8_t ch = (uint8_t)(*r - '0');
        if (ch < 1U || ch > TH_SIM_CHANNELS) return PARSE_CHANNEL;
        if ((st = parse_deci(r + 2, &out->value)) != PARSE_OK) return st;
        /* No range check here on purpose: the value may be invalid (INV test). */
        out->id = CMD_SET_SIM_CH;
        out->channel = ch;
        return PARSE_OK;
    }
    return PARSE_UNKNOWN_CMD;
}

const char *Cmd_Name(CmdId id)
{
    switch (id) {
    case CMD_SET_LOW:      return "SET_LOW";
    case CMD_SET_HIGH:     return "SET_HIGH";
    case CMD_SET_SIM_CH:   return "SET_SIM_CH";
    case CMD_INJECT_FAULT: return "INJECT_FAULT";
    case CMD_RESET_FAULT:  return "RESET_FAULT";
    default:               return "NONE";
    }
}

const char *Cmd_ParseReason(ParseStatus st)
{
    switch (st) {
    case PARSE_BAD_ARG: return "BAD_ARGUMENT";
    case PARSE_RANGE:   return "OUT_OF_RANGE_0_150";
    case PARSE_CHANNEL: return "BAD_CHANNEL_USE_1_2_3";
    default:            return "UNKNOWN_COMMAND";
    }
}