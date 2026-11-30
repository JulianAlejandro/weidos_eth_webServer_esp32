#ifndef WEIDOS_MODBUS_RTU_SERVER_H
#define WEIDOS_MODBUS_RTU_SERVER_H

#include <ModbusRTUServer.h>
#include <RS485.h>

/**
 * @class WeidosModbusRtuServer
 * @brief Servidor Modbus RTU que encapsula el mapa de memoria de las entradas
 *        físicas del Weidos ESP32 A1 (solo Discrete Inputs, FC 02).
 *
 * El mapa se configura automáticamente en begin() y se refresca en poll(),
 * de modo que quien lo use no puede reconfigurar bloques ni escribir valores.
 */
class WeidosModbusRtuServer : public ModbusRTUServerClass {
public:
    static constexpr int START_ADDRESS = 0;
    static constexpr int DISCRETE_COUNT = 8;

    explicit WeidosModbusRtuServer(RS485Class& rs485 = RS485);

    /**
     * @brief Inicializa RS485 y el servidor Modbus RTU con el mapa de entradas.
     * @param slaveAddress Dirección Modbus del esclavo.
     * @param baudrate Velocidad del bus.
     * @param config Configuración serie (por defecto 8N2).
     * @return true si el servidor y el mapa se configuraron correctamente.
     */
    bool begin(uint8_t slaveAddress, unsigned long baudrate,
               uint16_t config = (uint16_t)SERIAL_8N2);

    /**
     * @brief Sincroniza las entradas físicas con los Discrete Inputs del mapa.
     */
    void updatePhysicalIO();

    /**
     * @brief Refresca el mapa y atiende las peticiones Modbus RTU entrantes.
     */
    void poll() override;

    /**
     * @brief Lee un Discrete Input del mapa.
     * @param address Dirección 0..DISCRETE_COUNT-1.
     * @return 1/0, o -1 si la dirección está fuera de rango.
     */
    int readDiscreteInput(int address);

private:
    RS485Class& _rs485;
    uint8_t _values[DISCRETE_COUNT];

    static const uint32_t INPUT_PINS[DISCRETE_COUNT];

    // API de configuración y escritura bloqueada: el mapa es de solo lectura
    // desde fuera de la clase y su layout lo define este servidor.
    using ModbusRTUServerClass::configureCoils;
    using ModbusRTUServerClass::configureDiscreteInputs;
    using ModbusRTUServerClass::configureInputRegisters;
    using ModbusRTUServerClass::configureHoldingRegisters;

    using ModbusRTUServerClass::coilWrite;
    using ModbusRTUServerClass::holdingRegisterWrite;
    using ModbusRTUServerClass::registerMaskWrite;

    using ModbusRTUServerClass::discreteInputWrite;
    using ModbusRTUServerClass::writeDiscreteInputs;
    using ModbusRTUServerClass::inputRegisterWrite;
    using ModbusRTUServerClass::writeInputRegisters;
};

extern WeidosModbusRtuServer weidosModbusServer;

#endif
