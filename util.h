#ifndef _UTIL_H_
#define _UTIL_H_

#include <stdint.h>
#include <string.h>

#include "controller.h"

typedef float float32_t;

#define const_cast_(type) (type)(int)

#define NUMOF(array) (sizeof(array) / sizeof(array[0]))

#define COMP_CHECK_VAL(vall, valr) \
    extern char __dummy_size_check[(vall) == (valr) ? 1 : -1];

#define COMP_CHECK_VAL_FUNC(vall, valr) \
        COMP_CHECK_VAL(vall, valr) \
        (void)__dummy_size_check;

#define COMP_CHECK_SIZE(var, size) COMP_CHECK_VAL(sizeof(var), size)

#define COMP_CHECK_ARRAY(array, length) COMP_CHECK_VAL(NUMOF(array), length)

#ifndef UNUSED
#define UNUSED(X) (void)X      /* To avoid gcc/g++ warnings */
#endif

#ifndef __PACKED
#define __PACKED __attribute__((__packed__))
#endif

//#define ENUM_PACKED   enum __PACKED
#define ENUM_PACKED   enum
#define STRUCT_PACKED struct __PACKED

typedef struct {
    uint32_t result;
    uint32_t remainder;
}t_DivU32;

#if __CORTEX_M == 33

// multiply with subtract, using 32-bit operands and producing a 32-bit result
// result = op3 - op1 * op2
__STATIC_FORCEINLINE uint32_t __MLS (uint32_t op1, uint32_t op2, uint32_t op3)
{
  uint32_t result;

  __ASM volatile ("mls %0, %1, %2, %3" : "=r" (result) : "r" (op1), "r" (op2), "r" (op3) );
  return(result);
}

static t_DivU32 udiv(uint32_t dividend, uint32_t divisor) {
    t_DivU32 result;
    result.result = dividend / divisor;
#if 0
    result.remainder = __MLS(divisor, result.result, dividend);
#else
    // The generated assembly would be the same
    result.remainder = dividend % divisor;
#endif
    return result;
}

static uint32_t DivU32_U32U32(uint32_t dividend, uint32_t divisor);
static int32_t DivI32_I32I32(int32_t dividend, int32_t divisor);

#else
t_DivU32 udiv(uint32_t dividend, uint32_t divisor);

uint32_t DivU32_U32U32(uint32_t dividend, uint32_t divisor);
int32_t DivI32_I32I32(int32_t dividend, int32_t divisor);
#endif

#if 0
static inline void *memset(void *ptr_, int data, size_t size)
{
  uint8_t *ptr = ptr_;
  while(size > 0)
  {
    *ptr = data;
    ptr++;
    size--;
  }
  return ptr_;
}
#else
void *memset(void *ptr_, int data, size_t size);
#endif

void wait_us_rough(uint32_t t_us);

void systemSleepMs(uint32_t ms);

#endif /* _UTIL_H_ */
