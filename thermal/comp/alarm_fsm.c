#include "alarm_fsm.h"
#include "tick_math.h"

void AlarmFsm_Init(AlarmFsm *f, uint32_t on_ticks, uint32_t off_ticks, uint16_t max_beeps)
{
    *f = (AlarmFsm){ .state = ALARM_IDLE, .on_ticks = on_ticks,
                     .off_ticks = off_ticks, .max_beeps = max_beeps };
}

bool AlarmFsm_Trigger(AlarmFsm *f, uint32_t now)
{
    if (f->latched) {
        return false;             /* idempotent: never restarts the pattern */
    }
    f->latched = true;
    f->beeps = 0;
    f->state = ALARM_BUZZER_ON;
    f->state_start = now;
    return true;
}

void AlarmFsm_Reset(AlarmFsm *f)
{
    f->latched = false;
    f->state = ALARM_IDLE;
    f->beeps = 0;
}

bool AlarmFsm_Buzzer(const AlarmFsm *f) { return f->state == ALARM_BUZZER_ON; }

bool AlarmFsm_SequenceActive(const AlarmFsm *f)
{
    return f->state == ALARM_BUZZER_ON || f->state == ALARM_BUZZER_OFF;
}

bool AlarmFsm_Step(AlarmFsm *f, uint32_t now)
{
    switch (f->state) {
    case ALARM_BUZZER_ON:
        if (Tick_Reached(now, f->state_start, f->on_ticks)) {
            ++f->beeps;
            f->state = (f->max_beeps != 0U && f->beeps >= f->max_beeps)
                       ? ALARM_DONE : ALARM_BUZZER_OFF;
            f->state_start = now;
        }
        break;
    case ALARM_BUZZER_OFF:
        if (Tick_Reached(now, f->state_start, f->off_ticks)) {
            f->state = ALARM_BUZZER_ON;
            f->state_start = now;
        }
        break;
    case ALARM_IDLE:
    case ALARM_DONE:
    default:
        break;
    }
    return AlarmFsm_Buzzer(f);
}

uint32_t AlarmFsm_TicksToNext(const AlarmFsm *f, uint32_t now)
{
    uint32_t dur;
    switch (f->state) {
    case ALARM_BUZZER_ON:  dur = f->on_ticks;  break;
    case ALARM_BUZZER_OFF: dur = f->off_ticks; break;
    default:               return ALARM_NEVER;
    }
    const uint32_t el = Tick_Elapsed(now, f->state_start);
    return el >= dur ? 0U : dur - el;
}
