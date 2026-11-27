#ifndef MY_WEBSERVER_H
#define MY_WEBSERVER_H

#include <Arduino.h>
#include <Ethernet.h>
#include <FS.h>
#include <LittleFS.h>

class WeidosEthernetServer : public EthernetServer {
public:
    WeidosEthernetServer(uint16_t port) : EthernetServer(port) {}

    void begin(uint16_t port = 0) override {
        (void)port;
        EthernetServer::begin();
    }
};

class MyWebServer {
private:
    WeidosEthernetServer _server;
    fs::FS* _fs;
    bool _ledEncendido;
    bool _resourcesOk;

    void procesarPeticion(EthernetClient& client, String& HTTP_req);
    void enviarArchivo(EthernetClient& client, const char* path, const char* contentType, bool sendLength = false);
    bool validateResources();

public:
    MyWebServer(uint16_t port, fs::FS& fileSystem);

    bool begin();
    void handleClient();

    bool resourcesOk() const { return _resourcesOk; }
    bool getLedStatus() const { return _ledEncendido; }
    void setLedStatus(bool status) { _ledEncendido = status; }
};

#endif
