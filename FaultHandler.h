#ifndef _FAULTHANDLER_H_
#define _FAULTHANDLER_H_

#include <stdint.h>

typedef enum {
  CAT_NoError,
  CAT_ResetReturn,
  CAT_HSI_Init,
  CAT_HSE_Init,
  CAT_Exception_0,
  CAT_Exception_1,
  CAT_Exception_2,
  CAT_Exception_3,
  CAT_Exception_4,
  CAT_InvalidISR,
  CAT_SchedLostInterrupt,
  CAT_StackError,
  CAT_TaskOverrun_1ms,
  CAT_TaskOverrun_10ms,
  CAT_TaskOverrun_500ms,
  CAT_SchedAtomicInvalid,
  CAT_InvalidParameter,
  CAT_VarInvalidValue,
  CAT_USBError,
  CAT_Debug,
  CAT_NOCP, // no cooprocessor - e.g. no FPU
  CAT_NoDisplay,
  CAT_FDCAN,
}t_CAT_ErrorCode;

void CAT_Error(t_CAT_ErrorCode Code, uint32_t SubCode) __attribute__ ((noreturn));

#endif /* _FAULTHANDLER_H_ */
