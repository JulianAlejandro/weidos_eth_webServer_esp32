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
    static constexpr size_t MAX_BODY_SIZE = 512;

    WeidosEthernetServer _server;
    fs::FS* _fs;
    bool _resourcesOk;

    void procesarPeticion(EthernetClient& client, const String& method,
                          const String& path, const String& body);
    void enviarArchivo(EthernetClient& client, const char* path,
                       const char* contentType);
    void enviarTexto(EthernetClient& client, int statusCode,
                     const char* statusText, const String& body);
    bool validateResources();

    bool procesarConfiguracion(const String& body, String& error);
    static bool extraerCampo(const String& body, const char* key, String& out);
    static bool parseEntero(const String& text, long& out);
    static void decodificarUrl(String& value);
    static bool esRtuConfigValido(const String& value);
    static bool esBaudrateValido(long baudrate);
    static bool esPinValido(long pin);
    static bool esPinReValido(long pin);

public:
    MyWebServer(uint16_t port, fs::FS& fileSystem);

    bool begin();
    void handleClient();

    bool resourcesOk() const { return _resourcesOk; }
};

#endif
