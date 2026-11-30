#include "ModbusEepromConfig.h"

#include <E2PROM.h>
#include <cstring>

namespace {

struct SerialEntry {
    const char* name;
    uint32_t code;
};

const SerialEntry kSerialEntries[] = {
    {"SERIAL_5N1", SERIAL_5N1},
    {"SERIAL_6N1", SERIAL_6N1},
    {"SERIAL_7N1", SERIAL_7N1},
    {"SERIAL_8N1", SERIAL_8N1},
    {"SERIAL_5N2", SERIAL_5N2},
    {"SERIAL_6N2", SERIAL_6N2},
    {"SERIAL_7N2", SERIAL_7N2},
    {"SERIAL_8N2", SERIAL_8N2},
    {"SERIAL_5E1", SERIAL_5E1},
    {"SERIAL_6E1", SERIAL_6E1},
    {"SERIAL_7E1", SERIAL_7E1},
    {"SERIAL_8E1", SERIAL_8E1},
    {"SERIAL_5E2", SERIAL_5E2},
    {"SERIAL_6E2", SERIAL_6E2},
    {"SERIAL_7E2", SERIAL_7E2},
    {"SERIAL_8E2", SERIAL_8E2},
    {"SERIAL_5O1", SERIAL_5O1},
    {"SERIAL_6O1", SERIAL_6O1},
    {"SERIAL_7O1", SERIAL_7O1},
    {"SERIAL_8O1", SERIAL_8O1},
    {"SERIAL_5O2", SERIAL_5O2},
    {"SERIAL_6O2", SERIAL_6O2},
    {"SERIAL_7O2", SERIAL_7O2},
    {"SERIAL_8O2", SERIAL_8O2}
};

bool isStandardBaudrate(uint32_t baudrate) {
    switch (baudrate) {
        case 1200:
        case 2400:
        case 4800:
        case 9600:
        case 19200:
        case 38400:
        case 57600:
        case 115200:
            return true;
        default:
            return false;
    }
}

bool isValidOutputPin(int pin) {
    if (pin < 0 || pin > 33) {
        return false;
    }
    if (pin >= 6 && pin <= 11) {
        return false;
    }
    if (pin == 20 || pin == 24) {
        return false;
    }
    if (pin >= 28 && pin <= 31) {
        return false;
    }
    return true;
}

bool isValidConfig(const EEPROMSystemConfig& cfg) {
    if (!isStandardBaudrate(cfg.baudrate)) {
        return false;
    }
    if (!isValidOutputPin(cfg.txPin) || !isValidOutputPin(cfg.dePin)) {
        return false;
    }
    if (cfg.rePin != -1 && !isValidOutputPin(cfg.rePin)) {
        return false;
    }
    if (cfg.txPin == cfg.dePin || cfg.txPin == cfg.rePin) {
        return false;
    }
    if (strcmp(serialConfigToString(cfg.rtuConfig), "UNKNOWN") == 0) {
        return false;
    }
    if (cfg.slaveId < 1 || cfg.slaveId > 247) {
        return false;
    }
    return true;
}

void updateCrc(EEPROMSystemConfig& cfg) {
    cfg.crc = calculateCRC16(reinterpret_cast<const uint8_t*>(&cfg),
                             offsetof(EEPROMSystemConfig, crc));
}

}  // namespace

uint16_t calculateCRC16(const uint8_t* data, size_t length) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; ++bit) {
            if (crc & 0x0001) {
                crc = static_cast<uint16_t>((crc >> 1) ^ 0xA001);
            } else {
                crc = static_cast<uint16_t>(crc >> 1);
            }
        }
    }
    return crc;
}

bool verifyConfigCRC(const EEPROMSystemConfig& cfg) {
    if (cfg.crc == 0) {
        return false;
    }
    const uint16_t computed = calculateCRC16(
        reinterpret_cast<const uint8_t*>(&cfg),
        offsetof(EEPROMSystemConfig, crc));
    return computed == cfg.crc;
}

bool serialConfigFromString(const String& text, uint32_t& out) {
    for (const SerialEntry& entry : kSerialEntries) {
        if (text == entry.name) {
            out = entry.code;
            return true;
        }
    }
    return false;
}

const char* serialConfigToString(uint32_t config) {
    for (const SerialEntry& entry : kSerialEntries) {
        if (config == entry.code) {
            return entry.name;
        }
    }
    return "UNKNOWN";
}

EEPROMSystemConfig makeDefaultConfig() {
    EEPROMSystemConfig cfg = {};
    cfg.magic = CONFIG_MAGIC_KEY;
    cfg.version = CONFIG_VERSION;
    cfg.baudrate = 9600;
    cfg.txPin = RS485_TX;
    cfg.dePin = RS485_DE;
    cfg.rePin = RS485_RE;
    cfg.rtuConfig = SERIAL_8N2;
    cfg.slaveId = 1;
    updateCrc(cfg);
    return cfg;
}

bool buildConfigFromWebValues(uint8_t slaveId,
                              uint32_t baudrate,
                              const String& rtuConfig,
                              EEPROMSystemConfig& out) {
    if (slaveId < 1 || slaveId > 247 || !isStandardBaudrate(baudrate)) {
        return false;
    }

    uint32_t serialCode = 0;
    if (!serialConfigFromString(rtuConfig, serialCode)) {
        return false;
    }

    EEPROMSystemConfig cfg = {};
    cfg.magic = CONFIG_MAGIC_KEY;
    cfg.version = CONFIG_VERSION;
    cfg.baudrate = baudrate;
    cfg.txPin = RS485_TX;
    cfg.dePin = RS485_DE;
    cfg.rePin = RS485_RE;
    cfg.rtuConfig = serialCode;
    cfg.slaveId = slaveId;
    updateCrc(cfg);

    if (!isValidConfig(cfg)) {
        return false;
    }

    out = cfg;
    return true;
}

bool loadConfigFromEeprom(EEPROMSystemConfig& cfg) {
    E2PROM.begin();
    E2PROM.get(EEPROM_SYSTEM_CONFIG_ADDR, cfg);

    if (cfg.magic != CONFIG_MAGIC_KEY) {
        Serial.println("EEPROM: magic invalido.");
        return false;
    }
    if (cfg.version != CONFIG_VERSION) {
        Serial.printf("EEPROM: version incompatible (%u).\n", (unsigned)cfg.version);
        return false;
    }
    if (!verifyConfigCRC(cfg)) {
        Serial.println("EEPROM: CRC invalido.");
        return false;
    }
    if (!isValidConfig(cfg)) {
        Serial.println("EEPROM: valores de configuracion invalidos.");
        return false;
    }

    return true;
}

bool saveConfigToEeprom(const EEPROMSystemConfig& source) {
    EEPROMSystemConfig cfg = source;
    cfg.magic = CONFIG_MAGIC_KEY;
    cfg.version = CONFIG_VERSION;
    updateCrc(cfg);

    if (!isValidConfig(cfg)) {
        Serial.println("EEPROM: configuracion invalida, no se guarda.");
        return false;
    }

    E2PROM.begin();
    E2PROM.put(EEPROM_SYSTEM_CONFIG_ADDR, cfg);

    EEPROMSystemConfig verify = {};
    E2PROM.get(EEPROM_SYSTEM_CONFIG_ADDR, verify);

    if (memcmp(&cfg, &verify, sizeof(cfg)) != 0) {
        Serial.println("EEPROM: verificacion de datos fallida.");
        return false;
    }
    if (!verifyConfigCRC(verify)) {
        Serial.println("EEPROM: verificacion de CRC fallida.");
        return false;
    }

    return true;
}

void printConfig(const EEPROMSystemConfig& cfg) {
    Serial.println("---- MODBUS RTU SLAVE CONFIG ----");
    Serial.printf("Baudrate: %u\r\n", (unsigned)cfg.baudrate);
    Serial.printf("Pines RTU (TX/DE/RE): %d / %d / %d\r\n",
                  cfg.txPin, cfg.dePin, cfg.rePin);
    Serial.printf("RTU Config: %s (0x%08X)\r\n",
                  serialConfigToString(cfg.rtuConfig),
                  (unsigned)cfg.rtuConfig);
    Serial.printf("Slave ID: %u\r\n", (unsigned)cfg.slaveId);
    Serial.println("---------------------------------");
}
