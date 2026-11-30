#pragma once

#include <Arduino.h>
#include <cstddef>
#include <cstdint>

#define EEPROM_SYSTEM_CONFIG_ADDR 0x0000
#define EEPROM_SYSTEM_CONFIG_SIZE 0x0100
#define CONFIG_MAGIC_KEY 0x4D425331
#define CONFIG_VERSION 4

#pragma pack(push, 1)
struct EEPROMSystemConfig {
    uint32_t magic;
    uint8_t version;
    uint32_t baudrate;
    int txPin;
    int dePin;
    int rePin;
    uint32_t rtuConfig;
    uint8_t slaveId;
    uint16_t crc;
};
#pragma pack(pop)

static_assert(sizeof(EEPROMSystemConfig) == 28,
              "EEPROMSystemConfig debe medir 28 bytes");
static_assert(sizeof(EEPROMSystemConfig) <= EEPROM_SYSTEM_CONFIG_SIZE,
              "EEPROMSystemConfig no cabe en su region de EEPROM");

uint16_t calculateCRC16(const uint8_t* data, size_t length);
bool verifyConfigCRC(const EEPROMSystemConfig& cfg);
bool serialConfigFromString(const String& text, uint32_t& out);
const char* serialConfigToString(uint32_t config);
EEPROMSystemConfig makeDefaultConfig();
bool buildConfigFromWebValues(uint8_t slaveId,
                              uint32_t baudrate,
                              const String& rtuConfig,
                              EEPROMSystemConfig& out);
bool loadConfigFromEeprom(EEPROMSystemConfig& cfg);
bool saveConfigToEeprom(const EEPROMSystemConfig& cfg);
void printConfig(const EEPROMSystemConfig& cfg);
