#ifndef SIM_MODEL_H
#define SIM_MODEL_H
#include "th_types.h"
/* Deterministic software temperature models for simulated channels 1..3.
 * Each model keeps its own private state (opaque). The target ("model input")
 * is owned by the configuration manager and passed in on every step. */
typedef struct SimModel SimModel;

SimModel *SimModel_Create(uint8_t sim_index);          /* 0..2 -> CH1..CH3 */
void      SimModel_Reset(SimModel *self, deci_t initial);
deci_t    SimModel_Step(SimModel *self, deci_t target); /* one 10 ms step   */
#endif
