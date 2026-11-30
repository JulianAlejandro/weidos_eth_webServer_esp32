#include <SPI.h>
#include <Ethernet.h>
#include <LittleFS.h>

#include "MyWebServer.h"
#include "config/ModbusEepromConfig.h"

byte mac[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED};
IPAddress ip(192, 168, 1, 177);
IPAddress dns(192, 168, 1, 1);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);

MyWebServer serverManager(80, LittleFS);
bool configResolved = false;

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
  Serial.println("Prueba finalizada. Reinicia para volver a configurar.");
}

void setup() {
  Serial.begin(115200);
  Serial.println("Web server de configuracion Modbus RTU - prueba EEPROM");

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
  if (configResolved) {
    delay(1000);
    return;
  }

  serverManager.tick();
  serverManager.handleClient();

  if (!serverManager.windowOpen()) {
    resolveConfiguration();
    configResolved = true;
  }
}
