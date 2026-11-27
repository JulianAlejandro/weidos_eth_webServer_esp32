#ifndef MY_WEBSERVER_H
#define MY_WEBSERVER_H

#include <Arduino.h>
#include <WiFi.h>
#include <FS.h>
#include <LittleFS.h>
#include <esp_https_server.h>

class MyWebServer {
private:
    httpd_handle_t _server_handle;
    fs::FS* _fs;
    bool _ledEncendido;
    uint16_t _port;

    static MyWebServer* _instance;

    static esp_err_t handlerLed(httpd_req_t *req);
    static esp_err_t handlerEstado(httpd_req_t *req);
    static esp_err_t handlerFile(httpd_req_t *req);

public:
    MyWebServer(uint16_t port, fs::FS &fileSystem);
    bool begin(const char* cert, size_t cert_len, const char* key, size_t key_len);
    void handleClient() {}
    bool getLedStatus() const { return _ledEncendido; }
    void setLedStatus(bool status) { _ledEncendido = status; }
};

#endif

