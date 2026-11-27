#include <WiFi.h>
#include <LittleFS.h>
#include "MyWebServer.h"

const char* ssid = "Juls";
const char* password = "tempura777";

MyWebServer serverManager(443, LittleFS);

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }
  Serial.println("Servidor HTTPS con Clase Prototipo");

  if (!LittleFS.begin(true)) {
    Serial.println("¡Error crítico en LittleFS!");
    return;
  }
  Serial.println("LittleFS montado correctamente.");

  File certFile = LittleFS.open("/cert.pem", "r");
  File keyFile = LittleFS.open("/key.pem", "r");
  if (!certFile || !keyFile) {
    Serial.println("¡Error: No se encontraron cert.pem o key.pem en LittleFS!");
    return;
  }

  size_t certLen = certFile.size();
  size_t keyLen = keyFile.size();
  char* certBuf = (char*)malloc(certLen + 1);
  char* keyBuf = (char*)malloc(keyLen + 1);
  certFile.readBytes(certBuf, certLen);
  keyFile.readBytes(keyBuf, keyLen);
  certBuf[certLen] = 0;
  keyBuf[keyLen] = 0;
  certFile.close();
  keyFile.close();

  WiFi.begin(ssid, password);
  Serial.print("Conectando a WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Conectado! IP: ");
  Serial.println(WiFi.localIP());

  if (serverManager.begin(certBuf, certLen, keyBuf, keyLen)) {
    Serial.print("Servidor HTTPS listo en https://");
    Serial.print(WiFi.localIP());
    Serial.println("/");
  }
}

void loop() {
  serverManager.handleClient();
  delay(10);
}
