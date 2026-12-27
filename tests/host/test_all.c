/* Host-side tests of the pure components: gcc, no STM32, no RTOS. */
#include <stdio.h>
#include <string.h>
#include "temp_filter.h"
#include "sim_model.h"
#include "config_mgr.h"
#include "control_logic.h"
#include "alarm_fsm.h"
#include "cmd_parser.h"
#include "fmt.h"
#include "tick_math.h"

static int fails, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

static void test_filter_interleaved(void)
{
    /* Reference run: each instance alone. */
    TempFilter *ra = TempFilter_Create(0);
    deci_t refA[4]; const deci_t inA[4] = {300, 320, 340, 360};
    for (int i = 0; i < 4; ++i) refA[i] = TempFilter_Update(ra, inA[i], true).value;
    TempFilter *rb = TempFilter_Create(1);
    deci_t refB[4]; const deci_t inB[4] = {500, 480, 460, 440};
    for (int i = 0; i < 4; ++i) refB[i] = TempFilter_Update(rb, inB[i], true).value;

    /* Interleaved run on fresh instances: results must be identical. */
    TempFilter *a = TempFilter_Create(0), *b = TempFilter_Create(1);
    CHECK(a != b);
    for (int i = 0; i < 4; ++i) {
        CHECK(TempFilter_Update(a, inA[i], true).value == refA[i]);
        CHECK(TempFilter_Update(b, inB[i], true).value == refB[i]);
    }
    CHECK(refA[0] == 300 && refB[0] == 500);          /* seeded, no ramp from 0 */
    CHECK(TempFilter_Create(TH_CHANNELS) == NULL);
}

static void test_filter_validity(void)
{
    TempFilter *f = TempFilter_Create(2);
    deci_t lv;
    CHECK(!TempFilter_LastValid(f, &lv));                        /* nothing yet */
    FilterResult r = TempFilter_Update(f, 300, true);
    CHECK(r.valid && r.value == 300);
    CHECK(TempFilter_LastValid(f, &lv) && lv == 300);
    r = TempFilter_Update(f, 1501, true);                        /* above 150 C */
    CHECK(!r.valid);
    r = TempFilter_Update(f, -1, true);                          /* below 0 C   */
    CHECK(!r.valid);
    CHECK(TempFilter_LastValid(f, &lv) && lv == 300);            /* last valid kept */
    r = TempFilter_Update(f, 1100, true);                        /* jump of 80 C > 70 C */
    CHECK(!r.valid);
    CHECK(r.value == 300);                                       /* filter did NOT use the bad sample */
    CHECK(TempFilter_LastValid(f, &lv) && lv == 300);
    r = TempFilter_Update(f, 999, false);                        /* ADC timeout: no sample */
    CHECK(!r.valid);
    r = TempFilter_Update(f, 360, true);                         /* +6 C from last valid: ok */
    CHECK(r.valid);
    CHECK(TempFilter_LastValid(f, &lv) && lv == 360);
    /* Jump of 90 C (10 -> 100): INV, and it stays INV (resync is disabled by default). */
    TempFilter *g = TempFilter_Create(3);
    (void)TempFilter_Update(g, 100, true);                       /* 10.0 C */
    r = TempFilter_Update(g, 1000, true);                        /* 100.0 C */
    CHECK(!r.valid);
    for (int i = 0; i < 50; ++i) r = TempFilter_Update(g, 1000, true);
#if TH_RESYNC_AFTER == 0
    CHECK(!r.valid);
    CHECK(TempFilter_LastValid(g, &lv) && lv == 100);
    r = TempFilter_Update(g, 600, true);                         /* 60 C: within 70 C of 10 C */
    CHECK(r.valid);
#endif
    /* Out-of-range simulated value (80.0 -> 800.0 C) is INV, not an error. */
    TempFilter *h = TempFilter_Create(1);
    (void)TempFilter_Update(h, 800, true);
    CHECK(!TempFilter_Update(h, 8000, true).valid);
}

static void test_filter_ignores_invalid(void)
{
    /* Two filters see the same VALID samples; one also gets invalid ones in between.
     * Their outputs must be identical: invalid samples never enter the filter. */
    TempFilter *a = TempFilter_Create(0), *b = TempFilter_Create(1);
    const deci_t good[6] = {500, 520, 540, 560, 580, 600};
    for (int i = 0; i < 6; ++i) {
        FilterResult ra = TempFilter_Update(a, good[i], true);
        if (i == 2 || i == 4) {
            CHECK(!TempFilter_Update(a, 9000, true).valid);     /* 900.0 C: out of range */
            CHECK(!TempFilter_Update(a, 9000, true).valid);
        }
        FilterResult rb = TempFilter_Update(b, good[i], true);
        CHECK(ra.valid && rb.valid && ra.value == rb.value);
    }
    deci_t lv;
    CHECK(TempFilter_LastValid(a, &lv) && lv == 600);
    /* "50 then 900": invalid shows raw in the caller, filter output stays at 50.0 */
    TempFilter *c = TempFilter_Create(2);
    (void)TempFilter_Update(c, 500, true);
    FilterResult rc = TempFilter_Update(c, 9000, true);
    CHECK(!rc.valid && rc.value == 500);
    rc = TempFilter_Update(c, 510, true);                       /* valid again: continues from 50.0 */
    CHECK(rc.valid && rc.value >= 500 && rc.value <= 510);
}

static void test_sim_models(void)
{
    SimModel *m1 = SimModel_Create(0), *m2 = SimModel_Create(1), *m3 = SimModel_Create(2);
    SimModel_Reset(m1, 350); SimModel_Reset(m2, 350); SimModel_Reset(m3, 350);
    deci_t v1 = 0, v3 = 0;
    for (int i = 0; i < 100; ++i) v1 = SimModel_Step(m1, 450);    /* slew 1/step */
    CHECK(v1 == 450);
    for (int i = 0; i < 2000; ++i) { v3 = SimModel_Step(m3, 450); (void)SimModel_Step(m2, 450); }
    CHECK(v3 == 450);
    /* determinism: same inputs -> same outputs */
    SimModel_Reset(m2, 350); deci_t x[50];
    for (int i = 0; i < 50; ++i) x[i] = SimModel_Step(m2, 420);
    SimModel_Reset(m2, 350);
    for (int i = 0; i < 50; ++i) CHECK(SimModel_Step(m2, 420) == x[i]);
}

static void test_config_qa5(void)
{
    Config_Init();
    ThermalConfig c0, c1; Config_Get(&c0);
    CHECK(c0.low == 300 && c0.high == 500);
    CHECK(Config_SetLow(600) == CFG_ERR_ORDER);        /* low >= high */
    CHECK(Config_SetHigh(250) == CFG_ERR_ORDER);       /* high <= low */
    CHECK(Config_SetLow(-10) == CFG_ERR_RANGE);
    CHECK(Config_SetHigh(1501) == CFG_ERR_RANGE);
    CHECK(Config_SetSimChannel(0, 300) == CFG_ERR_CHANNEL);
    CHECK(Config_SetSimChannel(4, 300) == CFG_ERR_CHANNEL);
    Config_Get(&c1);
    CHECK(memcmp(&c0, &c1, sizeof c0) == 0);           /* nothing changed */
    CHECK(Config_SetLow(400) == CFG_OK);
    CHECK(Config_SetHigh(600) == CFG_OK);
    CHECK(Config_SetSimChannel(2, 777) == CFG_OK);
    CHECK(Config_SetSimChannel(1, 8000) == CFG_OK);             /* 800.0 C: accepted (INV test) */
    CHECK(Config_SetSimChannel(3, -50) == CFG_OK);
    CHECK(Config_SetLow(350) == CFG_OK);                         /* unrelated commands still work */
    CHECK(Config_SetLow(400) == CFG_OK);
    Config_Get(&c1);
    CHECK(c1.low == 400 && c1.high == 600 && c1.sim_target[1] == 777);
}

static void test_parser(void)
{
    Command c;
    CHECK(Cmd_Parse("SET_LOW 30", &c) == PARSE_OK && c.id == CMD_SET_LOW && c.value == 300);
    CHECK(Cmd_Parse("SET_HIGH 55.5", &c) == PARSE_OK && c.id == CMD_SET_HIGH && c.value == 555);
    CHECK(Cmd_Parse("SET_SIM_CH 2 41.7", &c) == PARSE_OK && c.channel == 2 && c.value == 417);
    CHECK(Cmd_Parse("INJECT_FAULT", &c) == PARSE_OK && c.id == CMD_INJECT_FAULT);
    CHECK(Cmd_Parse("RESET_FAULT", &c) == PARSE_OK && c.id == CMD_RESET_FAULT);
    CHECK(Cmd_Parse("RESET_FAULT now", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOW", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOW ", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOW abc", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOW 30x", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOW 30 ", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOW 30.", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOW 30.55", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOW +30", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOW 99999999", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOW 151", &c) == PARSE_RANGE);
    CHECK(Cmd_Parse("SET_LOW -1", &c) == PARSE_RANGE);
    CHECK(Cmd_Parse("SET_SIM_CH 3 800", &c) == PARSE_OK && c.value == 8000);   /* accepted */
    CHECK(Cmd_Parse("SET_SIM_CH 1 -20", &c) == PARSE_OK && c.value == -200);
    CHECK(Cmd_Parse("SET_SIM_CH 1 abc", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_SIM_CH 0 30", &c) == PARSE_CHANNEL);
    CHECK(Cmd_Parse("SET_SIM_CH 4 30", &c) == PARSE_CHANNEL);
    CHECK(Cmd_Parse("SET_SIM_CH 2", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("INJECT_FAULT now", &c) == PARSE_BAD_ARG);
    CHECK(Cmd_Parse("SET_LOWER 30", &c) == PARSE_UNKNOWN_CMD);
    CHECK(Cmd_Parse("set_low 30", &c) == PARSE_UNKNOWN_CMD);
    CHECK(Cmd_Parse("HELLO", &c) == PARSE_UNKNOWN_CMD);
    CHECK(Cmd_Parse("", &c) == PARSE_UNKNOWN_CMD);
}

static void test_control(void)
{
    const ThermalConfig cfg = { .low = 300, .high = 500 };
    TempSnapshot s = { .max_channel = 0 };
    CHECK(ControlLogic_Demand(400, 300, 500) == 50);
    CHECK(ControlLogic_Demand(300, 300, 500) == 0);
    CHECK(ControlLogic_Demand(500, 300, 500) == 100);
    CHECK(ControlLogic_Demand(900, 300, 500) == 100);
    CHECK(ControlLogic_Demand(100, 300, 500) == 0);
    CHECK(ControlLogic_Demand(350, 300, 500) == 25);       /* linear */

    s.max_temp = 299; ControlOutput o = ControlLogic_Step(&s, true, &cfg);
    CHECK(!o.relay_on && o.demand_pct == 0 && !o.failsafe);      /* just below LOW */
    s.max_temp = 300; o = ControlLogic_Step(&s, true, &cfg);
    CHECK(o.relay_on);                                           /* at LOW: ON */
    s.max_temp = 301; o = ControlLogic_Step(&s, true, &cfg);
    CHECK(o.relay_on);
    s.max_temp = 299; o = ControlLogic_Step(&s, true, &cfg);
    CHECK(!o.relay_on);                                          /* no hysteresis */
    /* fail-safe */
    s.max_channel = TH_NO_CHANNEL; o = ControlLogic_Step(&s, true, &cfg);
    CHECK(o.failsafe && o.relay_on && o.demand_pct == 100);
    s.max_channel = 0; s.max_temp = 100; o = ControlLogic_Step(&s, false, &cfg);
    CHECK(o.failsafe && o.relay_on);
}

static void test_alarm_fsm(void)
{
    AlarmFsm f; AlarmFsm_Init(&f, 200, 300, 0);
    CHECK(!AlarmFsm_Step(&f, 10) && AlarmFsm_TicksToNext(&f, 10) == ALARM_NEVER);
    CHECK(AlarmFsm_Trigger(&f, 1000));
    CHECK(!AlarmFsm_Trigger(&f, 1100));                 /* idempotent */
    CHECK(AlarmFsm_Buzzer(&f));
    CHECK(AlarmFsm_TicksToNext(&f, 1050) == 150);
    CHECK(AlarmFsm_Step(&f, 1199));                      /* not yet */
    CHECK(!AlarmFsm_Step(&f, 1200));                     /* ON -> OFF */
    CHECK(!AlarmFsm_Step(&f, 1499));
    CHECK(AlarmFsm_Step(&f, 1500));                      /* OFF -> ON */
    /* Tick wrap: start 10 ticks before overflow. */
    AlarmFsm w; AlarmFsm_Init(&w, 200, 300, 0);
    const uint32_t start = 0xFFFFFFF6UL;                  /* 4294967286 */
    AlarmFsm_Trigger(&w, start);
    CHECK(AlarmFsm_Step(&w, 0xFFFFFFFFUL));
    CHECK(AlarmFsm_Step(&w, 150));                        /* 160 ticks elapsed */
    CHECK(AlarmFsm_TicksToNext(&w, 150) == 40);
    CHECK(!AlarmFsm_Step(&w, 190));                       /* 200 elapsed -> OFF */
    CHECK(Tick_Reached(5, 0xFFFFFFFAUL, 10));             /* 11 ticks >= 10 */
    CHECK(!Tick_Reached(3, 0xFFFFFFFAUL, 10));            /* 9 ticks  <  10 */
    /* Bounded beeps. */
    AlarmFsm b; AlarmFsm_Init(&b, 10, 10, 2);
    AlarmFsm_Trigger(&b, 0);
    for (uint32_t t = 0; t < 200; ++t) (void)AlarmFsm_Step(&b, t);
    CHECK(b.state == ALARM_DONE && b.beeps == 2 && b.latched);
    CHECK(AlarmFsm_TicksToNext(&b, 500) == ALARM_NEVER);
    /* RESET_FAULT path: reset returns to IDLE and allows a new trigger. */
    AlarmFsm_Reset(&b);
    CHECK(!b.latched && b.state == ALARM_IDLE && !AlarmFsm_Buzzer(&b));
    CHECK(AlarmFsm_Trigger(&b, 1000) && AlarmFsm_Buzzer(&b));
}

static void test_fmt(void)
{
    char b[16]; size_t n = 0;
    n = Fmt_Deci(b, sizeof b, n, 261); n = Fmt_Char(b, sizeof b, n, ','); n = Fmt_Deci(b, sizeof b, n, -5);
    b[n] = 0; CHECK(strcmp(b, "26.1,-0.5") == 0);
    n = 0; n = Fmt_U32(b, 4, n, 123456); CHECK(n == 4);  /* bounded */
    n = 0; n = Fmt_U32(b, sizeof b, n, 0); b[n] = 0; CHECK(strcmp(b, "0") == 0);
}

int main(void)
{
    test_filter_interleaved(); test_filter_validity(); test_filter_ignores_invalid(); test_sim_models(); test_config_qa5();
    test_parser(); test_control(); test_alarm_fsm(); test_fmt();
    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}