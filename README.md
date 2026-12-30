# Gas Detection System using STM32F103C8T6

A simple embedded gas detection project built on the STM32F103C8T6 microcontroller (Standard Peripheral Library). It reads analog gas concentration data from an MQ-2 sensor via ADC1 (`PA0`), performs automatic warm-up and clean-air baseline calibration, and displays real-time ADC values, voltage, threshold, and alarm status (`NORMAL` / `DANGER`) on an SSD1306 I2C OLED display (`PB6`/`PB7`).
