#pragma once

#include <cstddef>
#include <cstdint>

#include "storage/IByteStorage.h"

class E2PROMByteStorage : public IByteStorage {
public:
    E2PROMByteStorage();

    void begin();

    bool read(uint32_t address, uint8_t* data, size_t length) override;
    bool write(uint32_t address, const uint8_t* data, size_t length) override;
};
