#ifndef CONFIG_MGR_H
#define CONFIG_MGR_H
#include "th_types.h"
/* Transactional configuration. Only the UART command task writes; any task
 * reads a consistent copy. A rejected change leaves the old values intact. */
typedef enum { CFG_OK = 0, CFG_ERR_RANGE, CFG_ERR_ORDER, CFG_ERR_CHANNEL } CfgStatus;

#define CFG_DEFAULT_LOW   300   /* 30.0 C */
#define CFG_DEFAULT_HIGH  500   /* 50.0 C */

void      Config_Init(void);
void      Config_Get(ThermalConfig *out);
CfgStatus Config_SetLow(deci_t value);
CfgStatus Config_SetHigh(deci_t value);
CfgStatus Config_SetSimChannel(uint8_t channel /* 1..3 */, deci_t value);
#endif
