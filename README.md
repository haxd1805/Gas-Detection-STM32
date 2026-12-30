# STM32 Gas Detection System (MQ-2 + LCD 16x2 I2C)

Dự án đọc cảm biến khí gas **MQ-2** (hoặc MQ-5 / MQ-135) bằng **STM32F103C8T6 (Blue Pill)**, hiển thị nồng độ và mức cảnh báo lên **LCD 16×2 I2C (PCF8574)** kèm LED xanh/đỏ và còi Buzzer.

## 1. Sơ đồ nối dây (Pinout)

| Linh kiện | Chân linh kiện | Chân STM32F103C8T6 | Ghi chú |
| :--- | :--- | :--- | :--- |
| **Cảm biến MQ-2** | `VCC` / `GND` | `5V` / `GND` | MQ-2 cần nguồn `5V` để đốt nóng đầu dò |
| **Cảm biến MQ-2** | `AO` (Analog) | **`PA0`** (`ADC1_IN0`) | Nên qua cầu phân áp `10kΩ / 20kΩ` để giới hạn tối đa `3.3V` |
| **Cảm biến MQ-2** | `DO` (Digital, tùy chọn) | **`PA1`** (`GPIO_Input`) | Tích cực mức thấp (`LOW` = có gas); không dùng thì bỏ trống |
| **LCD 16×2 I2C** | `VCC` / `GND` | `5V` / `GND` | |
| **LCD 16×2 I2C** | `SCL` / `SDA` | **`PB6`** / **`PB7`** (`I2C1`) | Địa chỉ mặc định `0x27` (đổi sang `0x3F` trong `lcd_i2c.h` nếu cần) |
| **LED Xanh (An toàn)** | Anode (+ qua trở `330Ω`) | **`PB0`** | Sáng khi bình thường |
| **LED Đỏ (Cảnh báo)** | Anode (+ qua trở `330Ω`) | **`PB1`** | Nhấp nháy khi Cảnh báo, sáng liên tục khi Nguy hiểm |
| **Còi Buzzer 5V/3.3V** | Chân kích (`+` hoặc `IN`) | **`PB12`** | Kêu ngắt quãng khi trạng thái `NGUY HIEM!!` |

## 2. Cấu trúc thư mục

```text
gas-detection/
├── gas-detection.ioc          # File cấu hình STM32CubeMX (STM32F103C8Tx, 72 MHz)
├── Core/
│   ├── Inc/
│   │   ├── main.h             # Định nghĩa chân GPIO
│   │   ├── lcd_i2c.h          # Driver LCD 16x2 I2C (PCF8574)
│   │   └── gas_sensor.h       # Đọc trung bình ADC + ngưỡng cảnh báo có trễ (hysteresis)
│   └── Src/
│       ├── main.c             # Chương trình chính
│       ├── lcd_i2c.c
│       └── gas_sensor.c
└── README.md
```

## 3. Cách mở & biên dịch trong STM32CubeIDE
1. Mở **STM32CubeIDE** → `File → New → STM32 Project from an Existing STM32CubeMX Configuration File (.ioc)` → chọn `C:\STM32\gas-detection\gas-detection.ioc` (hoặc tạo project `STM32F103C8Tx` mới rồi copy đè thư mục `Core/` vào).
2. Bấm **Generate Code** (CubeIDE tự sinh thư mục `Drivers/` HAL chuẩn cho `STM32F1xx`), đảm bảo giữ lại mã trong `Core/Src/main.c`, `lcd_i2c.c`, `gas_sensor.c`.
3. **Build (`Ctrl + B`)** và nạp xuống mạch qua **ST-Link V2** (`PA13 = SWDIO`, `PA14 = SWCLK`).

## 4. Tinh chỉnh ngưỡng cảnh báo
Mở `Core/Inc/gas_sensor.h`:
- `GAS_WARN_THRESHOLD`: ngưỡng **Cảnh báo** (mặc định `1200 / 4095`).
- `GAS_DANGER_THRESHOLD`: ngưỡng **Nguy hiểm** + bật còi (mặc định `1800 / 4095`).
- `GAS_HYSTERESIS`: khoảng trễ `80` giúp còi và LCD không bị nhấp nháy liên tục ngay ranh giới ngưỡng.
