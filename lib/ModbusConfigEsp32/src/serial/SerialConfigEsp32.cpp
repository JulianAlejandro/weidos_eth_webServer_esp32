#include "serial/SerialConfigEsp32.h"

#include <Arduino.h>

uint16_t serialFormatToUartConfig(const SerialFormat& format) {
    const bool even = format.parity == SerialParity::Even;
    const bool odd = format.parity == SerialParity::Odd;
    const bool twoStop = format.stopBits == 2;

    switch (format.dataBits) {
        case 5:
            if (even) return static_cast<uint16_t>(twoStop ? SERIAL_5E2 : SERIAL_5E1);
            if (odd) return static_cast<uint16_t>(twoStop ? SERIAL_5O2 : SERIAL_5O1);
            return static_cast<uint16_t>(twoStop ? SERIAL_5N2 : SERIAL_5N1);
        case 6:
            if (even) return static_cast<uint16_t>(twoStop ? SERIAL_6E2 : SERIAL_6E1);
            if (odd) return static_cast<uint16_t>(twoStop ? SERIAL_6O2 : SERIAL_6O1);
            return static_cast<uint16_t>(twoStop ? SERIAL_6N2 : SERIAL_6N1);
        case 7:
            if (even) return static_cast<uint16_t>(twoStop ? SERIAL_7E2 : SERIAL_7E1);
            if (odd) return static_cast<uint16_t>(twoStop ? SERIAL_7O2 : SERIAL_7O1);
            return static_cast<uint16_t>(twoStop ? SERIAL_7N2 : SERIAL_7N1);
        case 8:
        default:
            if (even) return static_cast<uint16_t>(twoStop ? SERIAL_8E2 : SERIAL_8E1);
            if (odd) return static_cast<uint16_t>(twoStop ? SERIAL_8O2 : SERIAL_8O1);
            return static_cast<uint16_t>(twoStop ? SERIAL_8N2 : SERIAL_8N1);
    }
}
