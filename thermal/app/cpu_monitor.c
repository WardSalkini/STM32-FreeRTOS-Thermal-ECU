#include "cpu_monitor.h"
#include "shared.h"
#include "Dwt.h"
#include "cpu_hooks.h"

void * volatile g_idleTcb;
volatile uint32_t g_idleCycles, g_idleStart;

static uint32_t winStart, winIdle;
static uint8_t  pct;

void CpuMon_Init(void)
{
    g_task[TID_IDLE] = xTaskGetIdleTaskHandle();
    g_idleTcb = (void *)g_task[TID_IDLE];
    winStart = Dwt_Now();
    winIdle = g_idleCycles;
}

void CpuMon_Sample(void)
{
    const uint32_t now = Dwt_Now();
    const uint32_t total = (uint32_t)(now - winStart);
    if (total < SystemCoreClock) {          /* 1 s window, wrap-safe */
        return;
    }
    const uint32_t idleNow = g_idleCycles;
    const uint32_t idle = (uint32_t)(idleNow - winIdle);
    winStart = now;
    winIdle = idleNow;
    const uint64_t idlePct = ((uint64_t)idle * 100U) / total;
    pct = idlePct >= 100U ? 0U : (uint8_t)(100U - (uint32_t)idlePct);
    g_diag.cpu_pct = pct;
    if (pct > g_diag.cpu_pct_max) g_diag.cpu_pct_max = pct;
}

uint8_t CpuMon_Percent(void) { return pct; }
