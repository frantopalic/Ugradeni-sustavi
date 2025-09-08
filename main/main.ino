#include <Arduino.h>
#include <Wire.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include "SensorLibrary.h"

#define SDA_PIN 12
#define SCL_PIN 22 


#define SERVICE_UUID        "181A"
#define TEMP_CHAR_UUID      "2A6E"
#define HUMIDITY_CHAR_UUID  "2A6F"
#define PRESSURE_CHAR_UUID  "2A6D"
#define DEVICE_NAME         "ESP32-H2-Sensors"

AHT20 aht20;
BMP280 bmp280;

BLEServer* pServer = nullptr;
BLEService* pService = nullptr;
BLECharacteristic* pTempCharacteristic = nullptr;
BLECharacteristic* pHumidityCharacteristic = nullptr;
BLECharacteristic* pPressureCharacteristic = nullptr;

bool deviceConnected = false;
bool oldDeviceConnected = false;

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
        Serial.println("Client connected");
    };

    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
        Serial.println("Client disconnected");
    }
};

void setupBLE() {
    Serial.println("Initializing BLE...");
    
    // inicijalizacija BLE uredaja
    BLEDevice::init(DEVICE_NAME);
    
    // kreiranje BLE servera
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());
    
    pService = pServer->createService(SERVICE_UUID);
    
    pTempCharacteristic = pService->createCharacteristic(
                            TEMP_CHAR_UUID,
                            BLECharacteristic::PROPERTY_READ |
                            BLECharacteristic::PROPERTY_NOTIFY
                          );
    
    pHumidityCharacteristic = pService->createCharacteristic(
                                HUMIDITY_CHAR_UUID,
                                BLECharacteristic::PROPERTY_READ |
                                BLECharacteristic::PROPERTY_NOTIFY
                              );
    
    pPressureCharacteristic = pService->createCharacteristic(
                                PRESSURE_CHAR_UUID,
                                BLECharacteristic::PROPERTY_READ |
                                BLECharacteristic::PROPERTY_NOTIFY
                              );
    
    pService->start();
    
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setScanResponse(false);
    pAdvertising->setMinPreferred(0x0);
    BLEDevice::startAdvertising();
    
    Serial.println("BLE Service started!");
    Serial.println("Device name: " + String(DEVICE_NAME));
    Serial.println("Connect with nRF Connect mobile app");
}

void updateBLECharacteristics(float temperature, float humidity, float pressure, bool aht_success, bool bmp_success) {
    if (deviceConnected) {

        if (aht_success) {
            String tempStr = String(temperature, 2) + "°C";
            pTempCharacteristic->setValue(tempStr.c_str());
            pTempCharacteristic->notify();
        }
        
        if (aht_success) {
            String humidityStr = String(humidity, 1) + "%";
            pHumidityCharacteristic->setValue(humidityStr.c_str());
            pHumidityCharacteristic->notify();
        }
        
        if (bmp_success) {
            float pressureHPa = pressure / 100.0;
            String pressureStr = String(pressure, 0) + " Pa (" + String(pressureHPa, 2) + " hPa)";
            pPressureCharacteristic->setValue(pressureStr.c_str());
            pPressureCharacteristic->notify();
        }
    }
}

void handleBLEConnection() {
    if (!deviceConnected && oldDeviceConnected) {
        delay(500);
        pServer->startAdvertising();
        Serial.println("Start advertising again");
        oldDeviceConnected = deviceConnected;
    }
    
    if (deviceConnected && !oldDeviceConnected) {
        oldDeviceConnected = deviceConnected;
    }
}

void setup() {
    Serial.begin(9600);
    while (!Serial) {
        delay(10);
    }
    
    Serial.println("\n=== ESP32-H2 Sensor Reader with BLE ===");
    Serial.println("Custom AHT20 + BMP280 Library + nRF Connect");
    Serial.println("==========================================");
    
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(100000);
    
    Serial.println("Initializing sensors...");
    
    Serial.print("AHT20: ");
    if (aht20.begin()) {
        Serial.println("✓ Connected and initialized");
    } else {
        Serial.println("✗ Failed to initialize");
    }
    
    Serial.print("BMP280: ");
    if (bmp280.begin()) {
        Serial.println("✓ Connected and initialized");
    } else {
        Serial.println("✗ Failed to initialize");
    }
    
    setupBLE();
    
    Serial.println("\nStarting sensor readings...");
    Serial.println("Temp(°C)\tHumidity(%)\tPressure(Pa)\tBLE Status");
    Serial.println("------------------------------------------------------------------------");
    
    delay(1000);
}

void loop() {
    handleBLEConnection();
    
    float aht_temp, aht_humidity;
    bool aht_success = aht20.readTemperatureHumidity(aht_temp, aht_humidity);
    
    float bmp_temp, bmp_pressure;
    bool bmp_success = bmp280.readTemperaturePressure(bmp_temp, bmp_pressure);
    
    updateBLECharacteristics(aht_temp, aht_humidity, bmp_pressure, aht_success, bmp_success);
    
    if (aht_success) {
        Serial.print(aht_temp, 2);
    } else {
        Serial.print("ERROR");
    }
    Serial.print("\t\t");
    
    if (aht_success) {
        Serial.print(aht_humidity, 1);
    } else {
        Serial.print("ERROR");
    }
    Serial.print("\t\t");
    
    if (bmp_success) {
        Serial.print(bmp_pressure, 1);
    } else {
        Serial.print("ERROR");
    }
    Serial.print("\t\t");
    
    if (deviceConnected) {
        Serial.print("Connected");
    } else {
        Serial.print("Advertising");
    }
    Serial.println();
    
    delay(2000);
}