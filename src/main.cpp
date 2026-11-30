#include <SPI.h>
#include <Ethernet.h>
#include <LittleFS.h>
#include "MyWebServer.h"

byte mac[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED};
IPAddress ip(192, 168, 1, 177);
IPAddress dns(192, 168, 1, 1);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);

MyWebServer serverManager(80, LittleFS);

void setup() {
  Serial.begin(115200);
  Serial.println("Servidor web de configuracion Modbus RTU");

  if (!LittleFS.begin(false)) {
    Serial.println("ERROR: LittleFS no monta. Ejecuta 'pio run -t uploadfs'.");
    return;
  }
  Serial.println("LittleFS montado correctamente.");

  Ethernet.init(ETHERNET_CS);
  Ethernet.begin(mac, ip, dns, gateway, subnet);

  if (Ethernet.hardwareStatus() == EthernetNoHardware) {
    Serial.println("ERROR: hardware Ethernet no encontrado.");
    while (true) {
      delay(1000);
    }
  }

  if (Ethernet.linkStatus() == LinkOFF) {
    Serial.println("AVISO: cable Ethernet no conectado.");
  }

  if (serverManager.begin()) {
    Serial.print("Servidor listo en http://");
    Serial.println(Ethernet.localIP());
  } else {
    Serial.println("Servidor web NO iniciado: faltan recursos (index.html/styles.css).");
  }
}

void loop() {
  serverManager.tick();
  serverManager.handleClient();
}
