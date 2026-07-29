
#ifndef MY_WEBSERVER_H
#define MY_WEBSERVER_H

#include <Arduino.h>
#include <WiFi.h>
#include <FS.h>
#include <LittleFS.h>

class WeidosWiFiServer : public WiFiServer {
public:
    WeidosWiFiServer(uint16_t port) : WiFiServer(port) {}
};

class MyWebServer {
private:
    WeidosWiFiServer _server;
    fs::FS* _fs;
    bool _ledEncendido;
    
    void encriptarYEnviarArchivo(WiFiClient& client, const char* path, const char* contentType, bool sendLength = false);
    void procesarPeticion(WiFiClient& client, String& HTTP_req);

public:
    // Constructor: Recibe el puerto del servidor y el sistema de archivos
    MyWebServer(uint16_t port, fs::FS &fileSystem);
    
    // Inicializa el servidor Ethernet
    void begin();
    
    // Método principal que debe llamarse continuamente en el loop() de Arduino
    void handleClient();
    
    // Métodos Get/Set por si el resto del programa necesita saber o cambiar el estado
    bool getLedStatus() const { return _ledEncendido; }
    void setLedStatus(bool status) { _ledEncendido = status; }
};

#endif


