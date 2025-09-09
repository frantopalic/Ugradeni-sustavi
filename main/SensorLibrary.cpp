#include "SensorLibrary.h"

// AHT20

AHT20::AHT20() {
    _address = AHT20_ADDRESS;
    _initialized = false;
}

bool AHT20::begin() {
    Wire.begin();
    
    // provjera je li uredaj spojen
    if (!isConnected()) {
        return false;
    }
    
    delay(40);
    
    softReset();
    delay(20);
    
    // inicijalizacija senzora
    Wire.beginTransmission(_address);
    Wire.write(AHT20_INIT_CMD);
    Wire.write(0x08);
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) {
        return false;
    }
    
    delay(10);
    
    // je li ispravno kalibriran
    uint8_t status = readStatus();
    if (!(status & AHT20_STATUS_CALIBRATED)) {
        return false;
    }
    
    _initialized = true;
    return true;
}

bool AHT20::isConnected() {
    Wire.beginTransmission(_address);
    return Wire.endTransmission() == 0;
}

void AHT20::softReset() {
    Wire.beginTransmission(_address);
    Wire.write(AHT20_SOFT_RESET_CMD);
    Wire.endTransmission();
    delay(20);
}

uint8_t AHT20::readStatus() {
    Wire.beginTransmission(_address);
    Wire.write(AHT20_STATUS_CMD);
    Wire.endTransmission();

    Wire.requestFrom(_address, (uint8_t)1);
    if (Wire.available()) {
        return Wire.read();
    }
    return 0;
}

bool AHT20::waitForMeasurement() {
    unsigned long startTime = millis();
    while (millis() - startTime < 100) { // 100ms timeout
        uint8_t status = readStatus();
        if (!(status & AHT20_STATUS_BUSY)) {
            return true;
        }
        delay(5);
    }
    return false;
}

bool AHT20::readTemperatureHumidity(float &temperature, float &humidity) {
    if (!_initialized) return false;
    
    // pokreni mjerenje
    Wire.beginTransmission(_address);
    Wire.write(AHT20_MEASURE_CMD);
    Wire.write(0x33);
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) {
        return false;
    }
    
    delay(80);
    
    if (!waitForMeasurement()) {
        return false;
    }
    
    // citanje mjerenja
    Wire.requestFrom(_address, (uint8_t)7);
    if (Wire.available() < 6) {
        return false;
    }
    
    uint8_t data[7];
    for (int i = 0; i < 7; i++) {
        data[i] = Wire.read();
    }
    
    // vlaznost
    uint32_t humidityRaw = ((uint32_t)data[1] << 12) | ((uint32_t)data[2] << 4) | (data[3] >> 4);
    humidity = ((float)humidityRaw * 100.0) / 1048576.0;
    
    // temperatura
    uint32_t temperatureRaw = (((uint32_t)data[3] & 0x0F) << 16) | ((uint32_t)data[4] << 8) | data[5];
    temperature = ((float)temperatureRaw * 200.0) / 1048576.0 - 50.0;
    
    return true;
}

float AHT20::readTemperature() {
    float temperature, humidity;
    if (readTemperatureHumidity(temperature, humidity)) {
        return temperature;
    }
    return NAN;
}

float AHT20::readHumidity() {
    float temperature, humidity;
    if (readTemperatureHumidity(temperature, humidity)) {
        return humidity;
    }
    return NAN;
}

// BMP280

BMP280::BMP280() {
    _address = BMP280_ADDRESS;
    _initialized = false;
}

bool BMP280::begin() {
    Wire.begin();
    
    // provjera ID Chipa
    uint8_t chipId = readRegister(BMP280_REG_CHIP_ID);
    if (chipId != BMP280_CHIP_ID) {
        // Try alternative address
        _address = 0x77;
        chipId = readRegister(BMP280_REG_CHIP_ID);
        if (chipId != BMP280_CHIP_ID) {
            _address = BMP280_ADDRESS; // reset na default
            return false;
        }
    }
    
    reset();
    delay(10);
    
    if (!readCalibrationData()) {
        return false;
    }
    
    // konfiguracija senzora
    writeRegister(BMP280_REG_CTRL_MEAS, 0x57);
    
    writeRegister(BMP280_REG_CONFIG, 0x10);
    
    _initialized = true;
    return true;
}

bool BMP280::isConnected() {
    Wire.beginTransmission(_address);
    return Wire.endTransmission() == 0;
}

void BMP280::reset() {
    writeRegister(BMP280_REG_RESET, 0xB6);
    delay(10);
}

uint8_t BMP280::readRegister(uint8_t reg) {
    Wire.beginTransmission(_address);
    Wire.write(reg);
    Wire.endTransmission();
    
    Wire.requestFrom(_address, (uint8_t)1);
    if (Wire.available()) {
        return Wire.read();
    }
    return 0;
}

void BMP280::writeRegister(uint8_t reg, uint8_t value) {
    Wire.beginTransmission(_address);
    Wire.write(reg);
    Wire.write(value);
    Wire.endTransmission();
}

uint16_t BMP280::readRegister16(uint8_t reg) {
    uint8_t msb = readRegister(reg);
    uint8_t lsb = readRegister(reg + 1);
    return (msb << 8) | lsb;
}

uint16_t BMP280::readRegister16_LE(uint8_t reg) {
    uint8_t lsb = readRegister(reg);
    uint8_t msb = readRegister(reg + 1);
    return (msb << 8) | lsb;
}

int16_t BMP280::readRegisterS16_LE(uint8_t reg) {
    return (int16_t)readRegister16_LE(reg);
}

uint32_t BMP280::readRegister24(uint8_t reg) {
    uint8_t msb = readRegister(reg);
    uint8_t lsb = readRegister(reg + 1);
    uint8_t xlsb = readRegister(reg + 2);
    return ((uint32_t)msb << 16) | ((uint32_t)lsb << 8) | xlsb;
}

bool BMP280::readCalibrationData() {
    _dig_T1 = readRegister16_LE(BMP280_REG_DIG_T1);
    _dig_T2 = readRegisterS16_LE(BMP280_REG_DIG_T2);
    _dig_T3 = readRegisterS16_LE(BMP280_REG_DIG_T3);
    
    _dig_P1 = readRegister16_LE(BMP280_REG_DIG_P1);
    _dig_P2 = readRegisterS16_LE(BMP280_REG_DIG_P2);
    _dig_P3 = readRegisterS16_LE(BMP280_REG_DIG_P3);
    _dig_P4 = readRegisterS16_LE(BMP280_REG_DIG_P4);
    _dig_P5 = readRegisterS16_LE(BMP280_REG_DIG_P5);
    _dig_P6 = readRegisterS16_LE(BMP280_REG_DIG_P6);
    _dig_P7 = readRegisterS16_LE(BMP280_REG_DIG_P7);
    _dig_P8 = readRegisterS16_LE(BMP280_REG_DIG_P8);
    _dig_P9 = readRegisterS16_LE(BMP280_REG_DIG_P9);
    
    return true;
}

float BMP280::readTemperature() {
    if (!_initialized) return NAN;
    
    int32_t adc_T = readRegister24(BMP280_REG_TEMP_MSB) >> 4;
    
    int32_t var1 = ((((adc_T >> 3) - ((int32_t)_dig_T1 << 1))) * ((int32_t)_dig_T2)) >> 11;
    int32_t var2 = (((((adc_T >> 4) - ((int32_t)_dig_T1)) * ((adc_T >> 4) - ((int32_t)_dig_T1))) >> 12) * ((int32_t)_dig_T3)) >> 14;
    
    _t_fine = var1 + var2;
    
    float T = (_t_fine * 5 + 128) >> 8;
    return T / 100.0;
}

float BMP280::readPressure() {
    if (!_initialized) return NAN;
    
    // prvo procitati temperaturu da se dobije t_fine
    readTemperature();
    
    int32_t adc_P = readRegister24(BMP280_REG_PRESS_MSB) >> 4;
    
    int64_t var1 = ((int64_t)_t_fine) - 128000;
    int64_t var2 = var1 * var1 * (int64_t)_dig_P6;
    var2 = var2 + ((var1 * (int64_t)_dig_P5) << 17);
    var2 = var2 + (((int64_t)_dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)_dig_P3) >> 8) + ((var1 * (int64_t)_dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)_dig_P1) >> 33;
    
    if (var1 == 0) {
        return 0; // izbjegavanje djeljenja s 0
    }
    
    int64_t p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)_dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)_dig_P8) * p) >> 19;
    
    p = ((p + var1 + var2) >> 8) + (((int64_t)_dig_P7) << 4);
    
    return (float)p / 256.0;
}

bool BMP280::readTemperaturePressure(float &temperature, float &pressure) {
    if (!_initialized) return false;
    
    temperature = readTemperature();
    pressure = readPressure();
    
    return !isnan(temperature) && !isnan(pressure);

}
