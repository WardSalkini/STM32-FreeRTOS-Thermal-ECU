#ifndef ADC_H
#define ADC_H
#include "Std_Types.h"
#define ADC_FULL_SCALE 4095U
typedef enum { ADC_OK = 0, ADC_TIMEOUT } AdcStatus;
/* ADC1 channel 0 (PA0), single software-triggered conversion, 71.5 cycle
 * sample time. Needs ADCCLK <= 14 MHz (Rcc_InitPll72 selects PCLK2/6). */
void      Adc1_Init(void);
AdcStatus Adc1_ReadCh0(uint16 *Raw);   /* bounded wait, never blocks forever */
#endif
