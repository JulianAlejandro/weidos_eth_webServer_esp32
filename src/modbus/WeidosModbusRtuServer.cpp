#include "WeidosModbusRtuServer.h"
#include <Arduino.h>

// Entradas físicas mapeadas a Discrete Inputs (orden = dirección Modbus)
const uint32_t WeidosModbusRtuServer::INPUT_PINS[DISCRETE_COUNT] = {
    DI_4, DI_5, DI_6, DI_7,
    ADI_0, ADI_1, ADI_2, ADI_3
};

WeidosModbusRtuServer weidosModbusServer;

WeidosModbusRtuServer::WeidosModbusRtuServer(RS485Class& rs485)
    : ModbusRTUServerClass(rs485), _rs485(rs485) {
    for (int i = 0; i < DISCRETE_COUNT; i++) {
        _values[i] = 0;
    }
}

bool WeidosModbusRtuServer::begin(uint8_t slaveAddress, unsigned long baudrate,
                                  uint16_t config) {
    // Configurar los pines RS485 ANTES de begin(): el begin base inicializa
    // el UART y hace pinMode() sobre DE/RE con los pines ya asignados.
    _rs485.setPins(RS485_TX, RS485_DE, RS485_RE);
    _rs485.setDelays(70, 70);
    _rs485.setTimeout(100);

    if (!ModbusRTUServerClass::begin(_rs485, slaveAddress, baudrate, config)) {
        return false;
    }

    // Único bloque del mapa: 8 Discrete Inputs en las direcciones 0..7
    if (ModbusRTUServerClass::configureDiscreteInputs(START_ADDRESS, DISCRETE_COUNT) != 1) {
        return false;
    }

    for (int i = 0; i < DISCRETE_COUNT; i++) {
        pinMode(INPUT_PINS[i], INPUT);
    }

    updatePhysicalIO();

    return true;
}

void WeidosModbusRtuServer::updatePhysicalIO() {
    for (int i = 0; i < DISCRETE_COUNT; i++) {
        _values[i] = digitalRead(INPUT_PINS[i]) ? 1 : 0;
    }
    ModbusRTUServerClass::writeDiscreteInputs(START_ADDRESS, _values, DISCRETE_COUNT);
}

void WeidosModbusRtuServer::poll() {
    updatePhysicalIO();
    ModbusRTUServerClass::poll();
}

int WeidosModbusRtuServer::readDiscreteInput(int address) {
    if (address < 0 || address >= DISCRETE_COUNT) {
        return -1;
    }
    return ModbusRTUServerClass::discreteInputRead(address);
}
