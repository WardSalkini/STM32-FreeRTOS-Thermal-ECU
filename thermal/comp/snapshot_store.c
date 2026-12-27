#include "snapshot_store.h"
#include "th_port.h"

static TempSnapshot latest;
static bool         have;

/* ~40 byte copy inside a critical section: a few microseconds at 72 MHz.
 * A seqlock would be wrong here: a higher-priority reader that preempts the
 * writer mid-update would spin forever. */
void Snapshot_Publish(const TempSnapshot *s)
{
    TH_ENTER_CRITICAL();
    latest = *s;
    have = true;
    TH_EXIT_CRITICAL();
}

bool Snapshot_Read(TempSnapshot *out)
{
    TH_ENTER_CRITICAL();
    *out = latest;
    const bool ok = have;
    TH_EXIT_CRITICAL();
    return ok;
}
