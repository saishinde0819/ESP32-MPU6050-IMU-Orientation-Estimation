# ESP32 + MPU6050 IMU Orientation Estimation

A beginner-friendly embedded systems project for an ESP32 DevKit and MPU6050 6-axis IMU. It reads acceleration and angular velocity over I2C, calibrates gyro bias at startup, estimates roll and pitch with a complementary filter, integrates relative yaw, and streams CSV data to a PC.

**Scope:** This is a laboratory orientation-estimation demonstration, not a navigation-grade INS. MPU6050 has no magnetometer; yaw drifts. This project does not calculate reliable position or provide certified navigation.

## 1. Required hardware

- ESP32 DevKit V1 (or compatible ESP32 board)
- MPU6050 breakout module (GY-521 is common)
- 4 jumper wires
- USB data cable
- Breadboard (optional)

## 2. Exact wiring

| MPU6050 pin | ESP32 DevKit pin | Notes |
|---|---|---|
| VCC | 3V3 | Recommended for 3.3 V logic; check your breakout's spec |
| GND | GND | Common ground |
| SDA | GPIO 21 | I2C data |
| SCL | GPIO 22 | I2C clock |
| AD0 | GND (optional) | Selects I2C address 0x68; leave default if board already pulls it low |
| INT | Not connected | Not used by this firmware |

**Important voltage note:** ESP32 GPIO is 3.3 V only. Do not feed 5 V logic into SDA/SCL. Some GY-521 boards accept 5 V at VCC because they include a regulator, but not all MPU6050 breakouts are identical. Safest default is 3.3 V supply and 3.3 V I2C pull-ups.

### Wiring sketch

```text
ESP32 DevKit                 MPU6050 / GY-521
-------------                ----------------
3V3  ----------------------> VCC
GND  ----------------------> GND
GPIO 21 (SDA)  ------------> SDA
GPIO 22 (SCL)  ------------> SCL
GND  ----------------------> AD0 (optional, address 0x68)
```

## 3. Arduino IDE setup

1. Install Arduino IDE 2.x.
2. In Boards Manager, install **esp32 by Espressif Systems**.
3. In Library Manager, install:
   - Adafruit MPU6050
   - Adafruit Unified Sensor
   - Adafruit BusIO (usually installed as a dependency)
4. Open `firmware/esp32_mpu6050/esp32_mpu6050.ino`.
5. Select your ESP32 board (for example, **ESP32 Dev Module**) and correct COM port.
6. Upload the sketch.
7. Open Serial Monitor at **115200 baud**.

## 4. Startup calibration

When powered, the board collects 1000 gyro samples. Keep the sensor completely still during this period. It calculates average X/Y/Z gyro offsets and subtracts them from later readings. If the board moves during calibration, the offsets will be wrong.

Place the sensor flat and still for the initial test. Roll and pitch should settle near 0 degrees (depending on mounting alignment and sensor offsets).

## 5. Test procedure

| Test | Steps | Expected result |
|---|---|---|
| Power and I2C | Power ESP32 and MPU6050 | No `MPU6050 not detected` error |
| Stationary | Leave board flat and still | Roll/pitch stable; gyro rates near zero |
| Roll | Slowly tilt left/right around X axis | Roll changes smoothly |
| Pitch | Slowly tilt forward/back around Y axis | Pitch changes smoothly |
| Yaw | Rotate around vertical Z axis | Yaw changes; may drift after rotation |
| Return to level | Return sensor to flat position | Roll/pitch return close to zero |
| Serial logging | Copy serial CSV rows to a `.csv` file | Columns can be plotted/analyzed |

## 6. CSV fields

`time_ms, roll_deg, pitch_deg, yaw_deg, ax_mps2, ay_mps2, az_mps2, gx_dps, gy_dps, gz_dps`

- `roll_deg`, `pitch_deg`: complementary-filter orientation estimates.
- `yaw_deg`: integrated Z-axis gyro rate; relative and drift-prone.
- `ax/ay/az`: acceleration in m/s².
- `gx/gy/gz`: bias-corrected angular rate in degrees/second.

## 7. Troubleshooting

**MPU6050 not detected**
- Check VCC and GND.
- Swap/check SDA and SCL.
- Confirm SDA is GPIO 21 and SCL is GPIO 22.
- Check whether AD0 selects address 0x68 or 0x69. The sketch currently uses 0x68.
- Try a basic I2C scanner if needed.

**Values are noisy**
- Secure the sensor; loose jumper wires and vibration cause noise.
- Keep it away from motors and high-current wires during bench testing.
- Check stable power and common ground.

**Roll/pitch signs are reversed**
- Sensor board orientation determines axis directions. Update the axis mapping/formulas for your mounting orientation; document the chosen convention.

**Yaw drifts**
- Expected: MPU6050 has no magnetometer. A heading reference and more advanced calibration/filtering are needed to limit yaw drift.

## 8. Project limitations

- Accelerometer tilt is affected by linear acceleration and vibration.
- Gyroscope bias changes with temperature and time.
- Yaw is not absolute and accumulates drift.
- No position/dead-reckoning output is implemented.
- Not intended for aircraft, defence platforms, vehicle control or safety-critical use.

## 9. GitHub upload

Create a repository named `esp32-mpu6050-imu-orientation`. Upload all files in this folder. Suggested description:

`ESP32 and MPU6050 embedded IMU project with gyro calibration, complementary-filter roll/pitch estimation and serial CSV telemetry.`

Only claim features on your resume after you have built and tested them.
