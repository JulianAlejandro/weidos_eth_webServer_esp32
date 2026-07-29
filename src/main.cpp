

#include <WiFi.h>
#include <LittleFS.h>
#include "MyWebServer.h"

const char* ssid = "Juls";
const char* password = "tempura777";

MyWebServer serverManager(80, LittleFS);

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }
  Serial.println("Servidor WiFi con Clase Prototipo");

  if (!LittleFS.begin(true)) {
    Serial.println("¡Error crítico en LittleFS!");
  } else {
    Serial.println("LittleFS montado correctamente.");
  }

  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Conectado! IP: ");
  Serial.println(WiFi.localIP());

  serverManager.begin();
  Serial.print("Servidor listo en: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  serverManager.handleClient();
}



