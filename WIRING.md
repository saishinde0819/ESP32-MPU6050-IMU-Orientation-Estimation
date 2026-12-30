# Wiring: ESP32 DevKit + MPU6050

| MPU6050 | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |
| AD0 | GND (optional; selects 0x68) |
| INT | Not connected |

Use 3.3 V logic. Never apply 5 V to ESP32 GPIO. Confirm your breakout's VCC requirements before connecting power.
