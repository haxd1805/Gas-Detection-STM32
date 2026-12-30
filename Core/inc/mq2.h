#ifndef __MQ2_H
#define __MQ2_H

#include "stm32f10x.h"

#define MQ2_WARMUP_SEC      60U     /* Thoi gian lam nong cam bien (giay)        */
#define MQ2_GAS_DELTA       400U    /* ADC tang hon muc nen bao nhieu -> bao dong */
#define MQ2_HYSTERESIS      100U    /* Vung tre de trang thai khong bi nhay       */
#define MQ2_MAX_BASELINE    2500U   /* Muc nen toi da hop le khi hieu chuan       */
#define MQ2_DEFAULT_BASE    1400U   /* Dung khi hieu chuan that bai (dang co gas) */

void     MQ2_Init(void);
uint16_t MQ2_ReadADC(void);
uint16_t MQ2_ReadAverage(uint8_t samples);
uint16_t MQ2_Calibrate(void);
uint16_t MQ2_GetBaseline(void);
uint8_t  MQ2_CheckGas(uint16_t value);
uint16_t MQ2_ToMillivolt(uint16_t adc);

#endif /* __MQ2_H */