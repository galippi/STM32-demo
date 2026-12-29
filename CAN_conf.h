#ifndef _CAN_CONF_H_
#define _CAN_CONF_H_

#define FDCANSEL_VAL ((LL_RCC_FDCAN_CLKSOURCE_HSE) >> RCC_CCIPR1_FDCANSEL_Pos)

#define CAN_TSEG1 11
#define CAN_TSEG2  4
#define CAN_SJW    1

#define CAN_DEV_ERROR(idx) CAT_Error(CAT_FDCAN, idx)

#endif /* _CAN_CONF_H_ */
