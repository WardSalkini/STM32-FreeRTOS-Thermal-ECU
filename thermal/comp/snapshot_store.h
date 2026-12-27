#ifndef SNAPSHOT_STORE_H
#define SNAPSHOT_STORE_H
#include "th_types.h"
/* Single writer (acquisition task), many readers. The reader gets the whole
 * snapshot from one acquisition cycle or nothing. */
void Snapshot_Publish(const TempSnapshot *s);
bool Snapshot_Read(TempSnapshot *out);      /* false until first publish */
#endif
