#include <SPI.h>
#include <Ethernet.h>
#include <LittleFS.h>

#include "MyWebServer.h"
#include "config/WebConfigSource.h"
#include "modbus/WeidosModbusRtuServer.h"

#include "core/DefaultConfigs.h"
#include "eeprom/E2PROMByteStorage.h"
#include "storage/EepromConfigStore.h"
#include "core/ModbusConfigProvider.h"
#include "core/ModbusConfigValidator.h"
#include "serial/SerialConfigEsp32.h"
#include "core/SerialFormatCodec.h"

byte mac[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED};
IPAddress ip(192, 168, 1, 177);
IPAddress dns(192, 168, 1, 1);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);

MyWebServer serverManager(80, LittleFS);
bool configResolved = false;
bool modbusStarted = false;

const unsigned long USB_LOG_INTERVAL_MS = 500;

ConfigRequirements makeRtuRequirements() {
  ConfigRequirements requirements;
  requirements.rtu = true;
  requirements.tcp = false;
  return requirements;
}

ModbusConfig g_defaults = DefaultConfigs::rtu(RS485_TX, RS485_DE, RS485_RE);
ConfigRequirements g_requirements = makeRtuRequirements();

E2PROMByteStorage eeprom;
EepromConfigStore store(eeprom, 0x0000, 0x0100);
ModbusConfigValidator validator;
ModbusConfigProvider provider(store, validator, g_defaults, g_requirements);
WebConfigSource webSource(serverManager, g_defaults);

void printInputs() {
  Serial.println("DI_4 DI_5 DI_6 DI_7 | ADI_0 ADI_1 ADI_2 ADI_3");
  for (int i = 0; i < WeidosModbusRtuServer::DISCRETE_COUNT; i++) {
    if (i == 4) {
      Serial.print("   |  ");
    } else if (i > 0) {
      Serial.print("     ");
    }
    Serial.print(weidosModbusServer.readDiscreteInput(i));
  }
  Serial.println();
}

void printConfig(const ModbusConfig& cfg) {
  Serial.printf("unitId: %u\n", (unsigned)cfg.unitId);
  Serial.printf("RTU baudrate: %lu\n", (unsigned long)cfg.rtu.baudrate);
  Serial.printf("RTU pins (tx/de/re): %d / %d / %d\n",
                cfg.rtu.txPin, cfg.rtu.dePin, cfg.rtu.rePin);
  Serial.printf("RTU format: %s\n", serialFormatToString(cfg.rtu.serial));
  Serial.printf("RTU UART config: 0x%04X\n",
                (unsigned)serialFormatToUartConfig(cfg.rtu.serial));
  Serial.printf("TCP IP: %u.%u.%u.%u port %u\n",
                cfg.tcp.ip[0], cfg.tcp.ip[1], cfg.tcp.ip[2], cfg.tcp.ip[3],
                (unsigned)cfg.tcp.port);
}

void resolveConfiguration() {
  ConfigLoadResult result = provider.load();

  Serial.printf("\r\nOrigen config: %s\r\n", configOriginToString(result.origin));

  if (!result.ok) {
    Serial.print("ERROR: ");
    Serial.println(result.message);
    return;
  }

  if (result.message[0] != '\0') {
    Serial.print("Aviso: ");
    Serial.println(result.message);
  }

  if (!result.persisted) {
    Serial.println("AVISO: configuracion no persistida en EEPROM.");
  }

  printConfig(result.config);

  const uint16_t uartConfig = serialFormatToUartConfig(result.config.rtu.serial);
  if (!weidosModbusServer.begin(result.config.unitId,
                                result.config.rtu.baudrate,
                                uartConfig)) {
    Serial.println("ERROR: no se pudo inicializar el servidor Modbus RTU.");
    return;
  }

  modbusStarted = true;
  Serial.printf("Modbus RTU Slave ONLINE (ID=%u, %lu baud, %s)\r\n",
                (unsigned)result.config.unitId,
                (unsigned long)result.config.rtu.baudrate,
                serialFormatToString(result.config.rtu.serial));
  printInputs();
}

void setup() {
  Serial.begin(115200);
  Serial.println("Web server de configuracion Modbus RTU + slave");

  eeprom.begin();
  if (!provider.addSource(&webSource)) {
    Serial.println("ERROR: no se pudo registrar WebConfigSource.");
  }

  bool webReady = false;

  if (!LittleFS.begin(false)) {
    Serial.println("ERROR: LittleFS no monta. Ejecuta 'pio run -t uploadfs'.");
  } else {
    Serial.println("LittleFS montado correctamente.");

    Ethernet.init(ETHERNET_CS);
    Ethernet.begin(mac, ip, dns, gateway, subnet);

    if (Ethernet.hardwareStatus() == EthernetNoHardware) {
      Serial.println("ERROR: hardware Ethernet no encontrado. Se omite la ventana web.");
    } else {
      if (Ethernet.linkStatus() == LinkOFF) {
        Serial.println("AVISO: cable Ethernet no conectado.");
      }

      webReady = serverManager.begin();
      if (webReady) {
        Serial.print("Servidor listo en http://");
        Serial.println(Ethernet.localIP());
      } else {
        Serial.println("Servidor web NO iniciado: faltan recursos (index.html/styles.css).");
      }
    }
  }

  if (!webReady) {
    configResolved = true;
    resolveConfiguration();
  }
}

void loop() {
  if (!configResolved) {
    serverManager.tick();
    serverManager.handleClient();

    if (!serverManager.windowOpen()) {
      configResolved = true;
      resolveConfiguration();
    }
    return;
  }

  if (modbusStarted) {
    weidosModbusServer.poll();

    static unsigned long lastLog = 0;
    unsigned long now = millis();
    if (now - lastLog >= USB_LOG_INTERVAL_MS) {
      lastLog = now;
      printInputs();
    }
  } else {
    delay(1000);
  }
}
