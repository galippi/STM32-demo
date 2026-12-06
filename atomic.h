#ifndef _ATOMIC_H_
#define _ATOMIC_H_

static uint8_t atomicSetU8(volatile uint8_t *var, uint8_t newVal)
{
  if (__LDREXB(var) == newVal) {
      __CLREX();
  }else
  if (__STREXB(newVal, var) == 0)
      return 1; // succesful set
  return 0; // not succesful
}

/** @brief Atomic lock
 * @retval 0=OK, !0=error */
static uint8_t atomicLock(volatile uint8_t *var)
{
  return atomicSetU8(var, 1) != 1;
}

static void atomicLockRelease(volatile uint8_t *var)
{
  *var = 0;
}

#endif
