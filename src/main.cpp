#include <SPI.h>
#include <Ethernet.h>
#include <LittleFS.h>

#include "MyWebServer.h"
#include "config/ModbusEepromConfig.h"
#include "modbus/WeidosModbusRtuServer.h"

byte mac[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED};
IPAddress ip(192, 168, 1, 177);
IPAddress dns(192, 168, 1, 1);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);

MyWebServer serverManager(80, LittleFS);
bool configResolved = false;
bool modbusStarted = false;

const unsigned long USB_LOG_INTERVAL_MS = 500;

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

void resolveConfiguration() {
  EEPROMSystemConfig cfg;
  const char* source = nullptr;

  if (serverManager.configReceived()) {
    const RtuConfigValues& webConfig = serverManager.currentConfig();

    if (buildConfigFromWebValues(webConfig.unitId, webConfig.baudrate,
                                 webConfig.rtuConfig, cfg)) {
      if (saveConfigToEeprom(cfg)) {
        source = "WEB";
      } else {
        Serial.println("ERROR: no se pudo guardar la configuracion web en EEPROM.");
      }
    } else {
      Serial.println("ERROR: la configuracion recibida por web no es valida.");
    }
  }

  if (source == nullptr) {
    if (loadConfigFromEeprom(cfg)) {
      source = "EEPROM";
    } else {
      cfg = makeDefaultConfig();
      if (saveConfigToEeprom(cfg)) {
        source = "DEFAULT";
      } else {
        Serial.println("ERROR: no se pudo guardar la configuracion por defecto.");
        source = "DEFAULT (no guardada)";
      }
    }
  }

  Serial.printf("\r\nOrigen config: %s\r\n", source);
  printConfig(cfg);

  if (!weidosModbusServer.begin(cfg.slaveId, cfg.baudrate,
                                (uint16_t)cfg.rtuConfig)) {
    Serial.println("ERROR: no se pudo inicializar el servidor Modbus RTU.");
    return;
  }

  modbusStarted = true;
  Serial.printf("Modbus RTU Slave ONLINE (ID=%u, %lu baud, %s)\r\n",
                (unsigned)cfg.slaveId,
                (unsigned long)cfg.baudrate,
                serialConfigToString(cfg.rtuConfig));
  printInputs();
}

void setup() {
  Serial.begin(115200);
  Serial.println("Web server de configuracion Modbus RTU + slave");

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
