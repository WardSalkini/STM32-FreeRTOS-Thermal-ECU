#ifndef TH_PORT_H
#define TH_PORT_H
/* One place that decides how components protect short shared copies. */
#ifdef THERMAL_HOST_TEST
  #define TH_ENTER_CRITICAL() ((void)0)
  #define TH_EXIT_CRITICAL()  ((void)0)
#else
  #include "FreeRTOS.h"
  #include "task.h"
  #define TH_ENTER_CRITICAL() taskENTER_CRITICAL()
  #define TH_EXIT_CRITICAL()  taskEXIT_CRITICAL()
#endif
#endif
