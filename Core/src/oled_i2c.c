#include "oled_i2c.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_i2c.h"
#include "stm32f10x_rcc.h"
#include <stdio.h>

#define OLED_I2C_TIMEOUT     10000U
#define OLED_CTRL_CMD        0x00U
#define OLED_CTRL_DATA       0x40U

/* Bang font 5x7 gon nhe (so 0-9, chu hoa A-Z va ky tu thong dung) */
typedef struct {
    char ch;
    uint8_t col[5];
} OLED_Glyph_t;

static const OLED_Glyph_t oled_font[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00}},
    {'0', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
    {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
    {'2', {0x62, 0x51, 0x49, 0x49, 0x46}},
    {'3', {0x22, 0x49, 0x49, 0x49, 0x36}},
    {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
    {'5', {0x2F, 0x49, 0x49, 0x49, 0x31}},
    {'6', {0x3E, 0x49, 0x49, 0x49, 0x32}},
    {'7', {0x01, 0x01, 0x71, 0x09, 0x07}},
    {'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
    {'9', {0x26, 0x49, 0x49, 0x49, 0x3E}},
    {'A', {0x7E, 0x09, 0x09, 0x09, 0x7E}},
    {'B', {0x7F, 0x49, 0x49, 0x49, 0x36}},
    {'C', {0x3E, 0x41, 0x41, 0x41, 0x22}},
    {'D', {0x7F, 0x41, 0x41, 0x41, 0x3E}},
    {'E', {0x7F, 0x49, 0x49, 0x49, 0x41}},
    {'F', {0x7F, 0x09, 0x09, 0x09, 0x01}},
    {'G', {0x3E, 0x41, 0x49, 0x49, 0x3A}},
    {'H', {0x7F, 0x08, 0x08, 0x08, 0x7F}},
    {'I', {0x00, 0x41, 0x7F, 0x41, 0x00}},
    {'J', {0x20, 0x40, 0x41, 0x3F, 0x01}},
    {'K', {0x7F, 0x08, 0x14, 0x22, 0x41}},
    {'L', {0x7F, 0x40, 0x40, 0x40, 0x40}},
    {'M', {0x7F, 0x02, 0x0C, 0x02, 0x7F}},
    {'N', {0x7F, 0x04, 0x08, 0x10, 0x7F}},
    {'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
    {'P', {0x7F, 0x09, 0x09, 0x09, 0x06}},
    {'Q', {0x3E, 0x41, 0x51, 0x21, 0x5E}},
    {'R', {0x7F, 0x09, 0x19, 0x29, 0x46}},
    {'S', {0x26, 0x49, 0x49, 0x49, 0x32}},
    {'T', {0x01, 0x01, 0x7F, 0x01, 0x01}},
    {'U', {0x3F, 0x40, 0x40, 0x40, 0x3F}},
    {'V', {0x1F, 0x20, 0x40, 0x20, 0x1F}},
    {'W', {0x3F, 0x40, 0x38, 0x40, 0x3F}},
    {'X', {0x63, 0x14, 0x08, 0x14, 0x63}},
    {'Y', {0x07, 0x08, 0x70, 0x08, 0x07}},
    {'Z', {0x61, 0x51, 0x49, 0x45, 0x43}},
    {':', {0x00, 0x00, 0x24, 0x00, 0x00}},
    {'.', {0x00, 0x00, 0x60, 0x00, 0x00}},
    {'-', {0x08, 0x08, 0x08, 0x08, 0x08}},
    {'!', {0x00, 0x00, 0x5F, 0x00, 0x00}},
    {'%', {0x23, 0x13, 0x08, 0x64, 0x62}},
    {'/', {0x40, 0x20, 0x10, 0x08, 0x04}}
};

/* Cau hinh I2C1 (PB6 = SCL, PB7 = SDA) - doi ten de khong trung I2C_Init() */
static void OLED_I2C_Config(void)
{
    GPIO_InitTypeDef gpio;
    I2C_InitTypeDef  i2c;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);

    gpio.GPIO_Pin   = GPIO_Pin_6 | GPIO_Pin_7;
    gpio.GPIO_Mode  = GPIO_Mode_AF_OD;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &gpio);

    I2C_DeInit(OLED_I2C_PORT);
    I2C_StructInit(&i2c);
    i2c.I2C_ClockSpeed          = 400000U;
    i2c.I2C_Mode                = I2C_Mode_I2C;
    i2c.I2C_DutyCycle           = I2C_DutyCycle_2;
    i2c.I2C_OwnAddress1         = 0x00U;
    i2c.I2C_Ack                 = I2C_Ack_Enable;
    i2c.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;

    I2C_Init(OLED_I2C_PORT, &i2c);
    I2C_Cmd(OLED_I2C_PORT, ENABLE);
}

static uint8_t OLED_I2C_WriteBytes(uint8_t control, const uint8_t *buf, uint16_t len)
{
    uint32_t timeout;
    uint16_t i;

    timeout = OLED_I2C_TIMEOUT;
    while (I2C_GetFlagStatus(OLED_I2C_PORT, I2C_FLAG_BUSY)) {
        if (--timeout == 0U) return 0U;
    }

    I2C_GenerateSTART(OLED_I2C_PORT, ENABLE);
    timeout = OLED_I2C_TIMEOUT;
    while (!I2C_CheckEvent(OLED_I2C_PORT, I2C_EVENT_MASTER_MODE_SELECT)) {
        if (--timeout == 0U) return 0U;
    }

    I2C_Send7bitAddress(OLED_I2C_PORT, OLED_I2C_ADDR, I2C_Direction_Transmitter);
    timeout = OLED_I2C_TIMEOUT;
    while (!I2C_CheckEvent(OLED_I2C_PORT, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) {
        if (--timeout == 0U) {
            I2C_GenerateSTOP(OLED_I2C_PORT, ENABLE);
            return 0U;
        }
    }

    I2C_SendData(OLED_I2C_PORT, control);
    timeout = OLED_I2C_TIMEOUT;
    while (!I2C_CheckEvent(OLED_I2C_PORT, I2C_EVENT_MASTER_BYTE_TRANSMITTED)) {
        if (--timeout == 0U) {
            I2C_GenerateSTOP(OLED_I2C_PORT, ENABLE);
            return 0U;
        }
    }

    for (i = 0U; i < len; i++) {
        I2C_SendData(OLED_I2C_PORT, buf[i]);
        timeout = OLED_I2C_TIMEOUT;
        while (!I2C_CheckEvent(OLED_I2C_PORT, I2C_EVENT_MASTER_BYTE_TRANSMITTED)) {
            if (--timeout == 0U) {
                I2C_GenerateSTOP(OLED_I2C_PORT, ENABLE);
                return 0U;
            }
        }
    }

    I2C_GenerateSTOP(OLED_I2C_PORT, ENABLE);
    return 1U;
}

static void OLED_WriteCmd(uint8_t cmd)
{
    (void)OLED_I2C_WriteBytes(OLED_CTRL_CMD, &cmd, 1U);
}

static const uint8_t *OLED_FindGlyph(char c)
{
    uint32_t i;
    uint32_t count = sizeof(oled_font) / sizeof(oled_font[0]);

    /* Tu dong chuyen chu thuong thanh chu hoa */
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - ('a' - 'A'));
    }

    for (i = 0U; i < count; i++) {
        if (oled_font[i].ch == c) {
            return oled_font[i].col;
        }
    }
    return oled_font[0].col; /* Mac dinh la khoang trang */
}

void OLED_Init(void)
{
    static const uint8_t init_cmds[] = {
        0xAEU,        /* Tat man hinh */
        0xD5U, 0x80U, /* Tan so clock */
        0xA8U, 0x3FU, /* Multiplex 64 dong */
        0xD3U, 0x00U, /* Display offset = 0 */
        0x40U,        /* Start line = 0 */
        0x8DU, 0x14U, /* Bat charge pump */
        0x20U, 0x02U, /* Page Addressing Mode */
        0xA1U,        /* Lat ngang (Segment remap) */
        0xC8U,        /* Lat doc (COM scan dir) */
        0xDAU, 0x12U, /* Cau hinh COM pins */
        0x81U, 0xCFU, /* Do tuong phan */
        0xD9U, 0xF1U, /* Pre-charge period */
        0xDBU, 0x40U, /* VCOMH level */
        0xA4U,        /* Hien thi theo RAM */
        0xA6U,        /* Che do thuong (khong dao mau) */
        0xAFU         /* Bat man hinh */
    };
    uint16_t i;

    OLED_I2C_Config();

    for (i = 0U; i < (sizeof(init_cmds) / sizeof(init_cmds[0])); i++) {
        OLED_WriteCmd(init_cmds[i]);
    }

    OLED_Clear();
}

void OLED_SetCursor(uint8_t x, uint8_t page)
{
    if (x >= OLED_WIDTH) {
        x = (uint8_t)(OLED_WIDTH - 1U);
    }
    if (page >= OLED_PAGES) {
        page = (uint8_t)(OLED_PAGES - 1U);
    }

    OLED_WriteCmd((uint8_t)(0xB0U | (page & 0x07U)));
    OLED_WriteCmd((uint8_t)(0x00U | (x & 0x0FU)));
    OLED_WriteCmd((uint8_t)(0x10U | ((x >> 4U) & 0x0FU)));
}

void OLED_ClearPage(uint8_t page)
{
    uint8_t zeros[16] = {0};
    uint8_t blk;

    OLED_SetCursor(0U, page);
    for (blk = 0U; blk < (OLED_WIDTH / 16U); blk++) {
        (void)OLED_I2C_WriteBytes(OLED_CTRL_DATA, zeros, 16U);
    }
}

void OLED_Clear(void)
{
    uint8_t p;
    for (p = 0U; p < OLED_PAGES; p++) {
        OLED_ClearPage(p);
    }
}

void OLED_PutChar(char c)
{
    uint8_t buf[6];
    const uint8_t *glyph = OLED_FindGlyph(c);
    uint8_t i;

    for (i = 0U; i < 5U; i++) {
        buf[i] = glyph[i];
    }
    buf[5] = 0x00U; /* 1 cot khoang cach giua cac ky tu */

    (void)OLED_I2C_WriteBytes(OLED_CTRL_DATA, buf, 6U);
}

void OLED_PutString(uint8_t x, uint8_t page, const char *str)
{
    OLED_SetCursor(x, page);
    while (*str != '\0') {
        OLED_PutChar(*str++);
    }
}

/* Ham tien ich hien thi nhanh giao dien cam bien khi gas MQ2 */
void OLED_ShowGasUI(uint16_t adc_val, uint8_t alarm_active)
{
    char line[22];

    OLED_PutString(10U, 0U, "GAS DETECTOR MQ2");
    OLED_PutString(0U,  1U, "---------------------");

    (void)snprintf(line, sizeof(line), "ADC: %-4u", (unsigned int)adc_val);
    OLED_PutString(0U, 3U, line);

    if (alarm_active != 0U) {
        OLED_PutString(0U, 5U, "STATUS: DANGER!   ");
    } else {
        OLED_PutString(0U, 5U, "STATUS: NORMAL    ");
    }
}