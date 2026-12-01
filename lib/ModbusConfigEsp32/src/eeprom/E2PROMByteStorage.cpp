#include "eeprom/E2PROMByteStorage.h"

#include <E2PROM.h>

namespace {
constexpr uint32_t E2PROM_SIZE = 0x10000UL;  // BR24T512: 64 KB
}

E2PROMByteStorage::E2PROMByteStorage() {}

void E2PROMByteStorage::begin() {
    E2PROM.begin();
}

bool E2PROMByteStorage::read(uint32_t address, uint8_t* data, size_t length) {
    if (data == nullptr) {
        return false;
    }

    if (address + static_cast<uint32_t>(length) > E2PROM_SIZE) {
        return false;
    }

    for (size_t i = 0; i < length; ++i) {
        data[i] = E2PROM.read(static_cast<int>(address + i));
    }

    return true;
}

bool E2PROMByteStorage::write(uint32_t address, const uint8_t* data, size_t length) {
    if (data == nullptr) {
        return false;
    }

    if (address + static_cast<uint32_t>(length) > E2PROM_SIZE) {
        return false;
    }

    for (size_t i = 0; i < length; ++i) {
        E2PROM.write(static_cast<int>(address + i), data[i]);
    }

    return true;
}
