#include "sim_model.h"
#include <stddef.h>

typedef enum { MODEL_SLEW, MODEL_LAG_FAST, MODEL_LAG_SLOW } ModelKind;

struct SimModel {
    ModelKind kind;
    deci_t    value;       /* model state, tenths of a degree */
    uint32_t  steps;
};

static SimModel pool[3] = {
    { MODEL_SLEW,     0, 0 },
    { MODEL_LAG_FAST, 0, 0 },
    { MODEL_LAG_SLOW, 0, 0 },
};

#define SLEW_DECI_PER_STEP   1     /* CH1: 10 C/s ramp                       */
#define LAG_FAST_DIV         16    /* CH2: tau ~ 160 ms                       */
#define LAG_SLOW_DIV         64    /* CH3: tau ~ 640 ms                       */

SimModel *SimModel_Create(uint8_t sim_index)
{
    return sim_index < 3U ? &pool[sim_index] : NULL;
}

void SimModel_Reset(SimModel *self, deci_t initial)
{
    self->value = initial;
    self->steps = 0;
}

static deci_t lag(deci_t value, deci_t target, int32_t div)
{
    deci_t diff = target - value;
    deci_t step = diff / div;
    if (step == 0 && diff != 0) {
        step = diff > 0 ? 1 : -1;          /* always converge to the target */
    }
    return value + step;
}

deci_t SimModel_Step(SimModel *self, deci_t target)
{
    ++self->steps;
    switch (self->kind) {
        case MODEL_SLEW:
            if (target > self->value + SLEW_DECI_PER_STEP)      self->value += SLEW_DECI_PER_STEP;
            else if (target < self->value - SLEW_DECI_PER_STEP) self->value -= SLEW_DECI_PER_STEP;
            else                                                self->value = target;
            return self->value;
        case MODEL_LAG_FAST:
            self->value = lag(self->value, target, LAG_FAST_DIV);
            return self->value;
        case MODEL_LAG_SLOW:
        default:
            self->value = lag(self->value, target, LAG_SLOW_DIV);
            return self->value;
    }
}