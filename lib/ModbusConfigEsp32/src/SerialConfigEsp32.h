#pragma once

#include <cstdint>

#include "ModbusConfig.h"

uint16_t serialFormatToUartConfig(const SerialFormat& format);
