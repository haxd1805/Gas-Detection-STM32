#include "stm32f10x.h"
#include "delay.h"
#include "mq2.h"
#include "oled_i2c.h"
#include <stdio.h>

int main(void)
{
    char     line[22];
    uint16_t gas_value;
    uint16_t base;
    uint8_t  gas_status;
    uint8_t  sec;

    /* SystemInit() da duoc goi trong file startup, khong can goi lai */
    Delay_Init();
    Delay_ms(100U);                 /* Cho OLED on dinh nguon */

    MQ2_Init();
    OLED_Init();

    /* ===== Lam nong cam bien ===== */
    OLED_PutString(16U, 0U, "MQ2 GAS SENSOR");
    OLED_PutString(0U,  2U, "WARMING UP...");
    for (sec = MQ2_WARMUP_SEC; sec > 0U; sec--) {
        (void)snprintf(line, sizeof(line), "WAIT: %2u S  ADC:%-4u",
                       (unsigned int)sec, (unsigned int)MQ2_ReadAverage(10U));
        OLED_PutString(0U, 4U, line);
        Delay_ms(1000U);
    }

    /* ===== Hieu chuan muc nen (khong khi sach) ===== */
    OLED_PutString(0U, 2U, "CALIBRATING...      ");
    base = MQ2_Calibrate();
    OLED_Clear();

    while (1)
    {
        gas_value  = MQ2_ReadAverage(10U);
        gas_status = MQ2_CheckGas(gas_value);

        OLED_PutString(10U, 0U, "GAS DETECTOR MQ2");
        OLED_PutString(0U,  1U, "---------------------");

        (void)snprintf(line, sizeof(line), "ADC : %-4u", (unsigned int)gas_value);
        OLED_PutString(0U, 2U, line);

        (void)snprintf(line, sizeof(line), "VOLT: %-4u MV", (unsigned int)MQ2_ToMillivolt(gas_value));
        OLED_PutString(0U, 3U, line);

        (void)snprintf(line, sizeof(line), "BASE: %-4u LIM:%-4u",
                       (unsigned int)base, (unsigned int)(base + MQ2_GAS_DELTA));
        OLED_PutString(0U, 4U, line);

        if (gas_status != 0U) {
            OLED_PutString(0U, 6U, "STATUS: DANGER!   ");
        } else {
            OLED_PutString(0U, 6U, "STATUS: NORMAL    ");
        }

        Delay_ms(300U);
    }
}