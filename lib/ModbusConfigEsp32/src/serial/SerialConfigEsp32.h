#pragma once

#include <cstdint>

#include "core/ModbusConfig.h"

uint16_t serialFormatToUartConfig(const SerialFormat& format);
