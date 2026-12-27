#ifndef ALARM_FSM_H
#define ALARM_FSM_H
#include <stdbool.h>
#include <stdint.h>
/* Non-blocking buzzer pattern: ON for on_ticks, OFF for off_ticks, repeated.
 * Each Step() is run-to-completion: it looks at the clock, takes at most one
 * transition and returns. It never waits. Time is a wrapping uint32 tick. */
typedef enum { ALARM_IDLE, ALARM_BUZZER_ON, ALARM_BUZZER_OFF, ALARM_DONE } AlarmState;

typedef struct {
    AlarmState state;
    uint32_t   state_start;
    uint32_t   on_ticks, off_ticks;
    uint16_t   max_beeps;       /* 0 = repeat while the fault is latched */
    uint16_t   beeps;
    bool       latched;
} AlarmFsm;

#define ALARM_NEVER 0xFFFFFFFFUL

void     AlarmFsm_Init(AlarmFsm *f, uint32_t on_ticks, uint32_t off_ticks, uint16_t max_beeps);
bool     AlarmFsm_Trigger(AlarmFsm *f, uint32_t now);    /* true if newly latched */
void     AlarmFsm_Reset(AlarmFsm *f);                    /* clear the fault: back to IDLE */
bool     AlarmFsm_Step(AlarmFsm *f, uint32_t now);       /* returns buzzer level  */
bool     AlarmFsm_Buzzer(const AlarmFsm *f);
bool     AlarmFsm_SequenceActive(const AlarmFsm *f);
uint32_t AlarmFsm_TicksToNext(const AlarmFsm *f, uint32_t now);
#endif
