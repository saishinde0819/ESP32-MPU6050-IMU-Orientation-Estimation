/*
  ESP32 + MPU6050 IMU Orientation Estimation
  - I2C sensor acquisition
  - Stationary gyro bias calibration at startup
  - Complementary filter for roll and pitch
  - Relative yaw from gyro integration (drifts over time)
  - CSV output at 115200 baud

  Educational bench prototype only. Not a certified INS or safety-critical system.
*/

#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <math.h>

Adafruit_MPU6050 mpu;

constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;
constexpr uint32_t SERIAL_BAUD = 115200;
constexpr uint16_t CAL_SAMPLES = 1000;
constexpr float ALPHA = 0.98f;              // complementary filter gyro weight
constexpr float RAD_TO_DEG_F = 57.2957795f;
constexpr uint32_t OUTPUT_INTERVAL_MS = 100; // 10 Hz CSV output

float gyroBiasX = 0.0f, gyroBiasY = 0.0f, gyroBiasZ = 0.0f;
float rollDeg = 0.0f, pitchDeg = 0.0f, yawDeg = 0.0f;
uint32_t previousUs = 0;
uint32_t previousPrintMs = 0;

void calibrateGyro() {
  Serial.println("# Keep MPU6050 still and level: gyro calibration starting");
  double sx = 0.0, sy = 0.0, sz = 0.0;
  sensors_event_t accel, gyro, temp;

  for (uint16_t i = 0; i < CAL_SAMPLES; ++i) {
    mpu.getEvent(&accel, &gyro, &temp);
    sx += gyro.gyro.x * RAD_TO_DEG_F;
    sy += gyro.gyro.y * RAD_TO_DEG_F;
    sz += gyro.gyro.z * RAD_TO_DEG_F;
    delay(3);
  }

  gyroBiasX = sx / CAL_SAMPLES;
  gyroBiasY = sy / CAL_SAMPLES;
  gyroBiasZ = sz / CAL_SAMPLES;

  Serial.print("# Gyro bias (deg/s): ");
  Serial.print(gyroBiasX, 4); Serial.print(", ");
  Serial.print(gyroBiasY, 4); Serial.print(", ");
  Serial.println(gyroBiasZ, 4);
}

void initializeTiltFromAccelerometer() {
  sensors_event_t accel, gyro, temp;
  mpu.getEvent(&accel, &gyro, &temp);

  rollDeg = atan2f(accel.acceleration.y, accel.acceleration.z) * RAD_TO_DEG_F;
  pitchDeg = atan2f(-accel.acceleration.x,
                    sqrtf(accel.acceleration.y * accel.acceleration.y +
                          accel.acceleration.z * accel.acceleration.z)) * RAD_TO_DEG_F;
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(500);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  if (!mpu.begin(0x68, &Wire)) {
    Serial.println("# ERROR: MPU6050 not detected. Check wiring and I2C address.");
    while (true) delay(100);
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  delay(200);
  calibrateGyro();
  initializeTiltFromAccelerometer();

  previousUs = micros();
  Serial.println("time_ms,roll_deg,pitch_deg,yaw_deg,ax_mps2,ay_mps2,az_mps2,gx_dps,gy_dps,gz_dps");
}

void loop() {
  sensors_event_t accel, gyro, temp;
  mpu.getEvent(&accel, &gyro, &temp);

  const uint32_t nowUs = micros();
  float dt = (nowUs - previousUs) / 1000000.0f;
  previousUs = nowUs;

  // Avoid integrating after a long pause or invalid time interval.
  if (dt < 0.0001f || dt > 0.2f) {
    dt = 0.0f;
  }

  const float gx = gyro.gyro.x * RAD_TO_DEG_F - gyroBiasX;
  const float gy = gyro.gyro.y * RAD_TO_DEG_F - gyroBiasY;
  const float gz = gyro.gyro.z * RAD_TO_DEG_F - gyroBiasZ;

  const float accelRoll = atan2f(accel.acceleration.y, accel.acceleration.z) * RAD_TO_DEG_F;
  const float accelPitch = atan2f(-accel.acceleration.x,
      sqrtf(accel.acceleration.y * accel.acceleration.y +
            accel.acceleration.z * accel.acceleration.z)) * RAD_TO_DEG_F;

  if (dt > 0.0f) {
    rollDeg = ALPHA * (rollDeg + gx * dt) + (1.0f - ALPHA) * accelRoll;
    pitchDeg = ALPHA * (pitchDeg + gy * dt) + (1.0f - ALPHA) * accelPitch;
    yawDeg += gz * dt; // relative yaw only; will drift without a heading reference

    if (yawDeg > 180.0f) yawDeg -= 360.0f;
    if (yawDeg < -180.0f) yawDeg += 360.0f;
  }

  const uint32_t nowMs = millis();
  if (nowMs - previousPrintMs >= OUTPUT_INTERVAL_MS) {
    previousPrintMs = nowMs;

    Serial.print(nowMs); Serial.print(',');
    Serial.print(rollDeg, 2); Serial.print(',');
    Serial.print(pitchDeg, 2); Serial.print(',');
    Serial.print(yawDeg, 2); Serial.print(',');
    Serial.print(accel.acceleration.x, 3); Serial.print(',');
    Serial.print(accel.acceleration.y, 3); Serial.print(',');
    Serial.print(accel.acceleration.z, 3); Serial.print(',');
    Serial.print(gx, 3); Serial.print(',');
    Serial.print(gy, 3); Serial.print(',');
    Serial.println(gz, 3);
  }
}
