#ifndef SENSOR_LIBRARY_H
#define SENSOR_LIBRARY_H

#include <Wire.h>

// AHT20 konstante
#define AHT20_ADDRESS 0x38
#define AHT20_INIT_CMD 0xBE
#define AHT20_MEASURE_CMD 0xAC
#define AHT20_SOFT_RESET_CMD 0xBA
#define AHT20_STATUS_CMD 0x71
#define AHT20_STATUS_BUSY 0x80
#define AHT20_STATUS_CALIBRATED 0x08

// BMP280 konstante
#define BMP280_ADDRESS 0x77
#define BMP280_CHIP_ID 0x58
#define BMP280_REG_CHIP_ID 0xD0
#define BMP280_REG_RESET 0xE0
#define BMP280_REG_STATUS 0xF3
#define BMP280_REG_CTRL_MEAS 0xF4
#define BMP280_REG_CONFIG 0xF5
#define BMP280_REG_PRESS_MSB 0xF7
#define BMP280_REG_TEMP_MSB 0xFA

// BMP280 registri
#define BMP280_REG_DIG_T1 0x88
#define BMP280_REG_DIG_T2 0x8A
#define BMP280_REG_DIG_T3 0x8C
#define BMP280_REG_DIG_P1 0x8E
#define BMP280_REG_DIG_P2 0x90
#define BMP280_REG_DIG_P3 0x92
#define BMP280_REG_DIG_P4 0x94
#define BMP280_REG_DIG_P5 0x96
#define BMP280_REG_DIG_P6 0x98
#define BMP280_REG_DIG_P7 0x9A
#define BMP280_REG_DIG_P8 0x9C
#define BMP280_REG_DIG_P9 0x9E

class AHT20 {
private:
    uint8_t _address;
    bool _initialized;
    
    uint8_t readStatus();
    bool waitForMeasurement();
    
public:
    AHT20();
    bool begin();
    bool isConnected();
    void softReset();
    bool readTemperatureHumidity(float &temperature, float &humidity);
    float readTemperature();
    float readHumidity();
};

class BMP280 {
private:
    uint8_t _address;
    bool _initialized;
    
    uint16_t _dig_T1;
    int16_t _dig_T2, _dig_T3;
    uint16_t _dig_P1;
    int16_t _dig_P2, _dig_P3, _dig_P4, _dig_P5, _dig_P6, _dig_P7, _dig_P8, _dig_P9;
    
    int32_t _t_fine; // za racunanje tlaka
    
    uint8_t readRegister(uint8_t reg);
    void writeRegister(uint8_t reg, uint8_t value);
    uint16_t readRegister16(uint8_t reg);
    uint16_t readRegister16_LE(uint8_t reg);
    int16_t readRegisterS16_LE(uint8_t reg);
    uint32_t readRegister24(uint8_t reg);
    
    bool readCalibrationData();
    
public:
    BMP280();
    bool begin();
    bool isConnected();
    void reset();
    float readTemperature();
    float readPressure();
    bool readTemperaturePressure(float &temperature, float &pressure);
};

#endif