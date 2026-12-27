#ifndef CMD_PARSER_H
#define CMD_PARSER_H
#include "th_types.h"
/* Pure text -> command parser. Input is one line without CR/LF. Strict
 * grammar: exact upper-case keyword, single spaces, no trailing characters. */
typedef enum { CMD_NONE, CMD_SET_LOW, CMD_SET_HIGH, CMD_SET_SIM_CH, CMD_INJECT_FAULT, CMD_RESET_FAULT } CmdId;
typedef enum { PARSE_OK = 0, PARSE_UNKNOWN_CMD, PARSE_BAD_ARG, PARSE_RANGE, PARSE_CHANNEL } ParseStatus;

typedef struct { CmdId id; uint8_t channel; deci_t value; } Command;

ParseStatus Cmd_Parse(const char *line, Command *out);
const char *Cmd_Name(CmdId id);
const char *Cmd_ParseReason(ParseStatus st);
#endif
