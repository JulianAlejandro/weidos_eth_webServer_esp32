#include "MyWebServer.h"

MyWebServer::MyWebServer(uint16_t port, fs::FS& fileSystem)
    : _server(port), _fs(&fileSystem), _ledEncendido(true), _resourcesOk(false) {}

bool MyWebServer::validateResources() {
    static const char* required[] = {"/index.html", "/styles.css", "/script.js"};
    bool ok = true;

    for (const char* path : required) {
        File file = _fs->open(path, "r");
        if (!file) {
            Serial.printf("FALTA: %s\n", path);
            ok = false;
            continue;
        }

        size_t size = file.size();
        file.close();

        if (size == 0) {
            Serial.printf("VACIO: %s\n", path);
            ok = false;
        } else {
            Serial.printf("OK: %s (%u bytes)\n", path, (unsigned)size);
        }
    }

    return ok;
}

bool MyWebServer::begin() {
    _resourcesOk = validateResources();
    if (!_resourcesOk) {
        Serial.println("Recursos web incompletos: servidor no iniciado.");
        return false;
    }

    _server.begin();
    Serial.println("MyWebServer HTTP iniciado en el puerto 80.");
    return true;
}

void MyWebServer::handleClient() {
    EthernetClient client = _server.available();
    if (!client) {
        return;
    }

    bool currentLineIsBlank = true;
    unsigned long timeout = millis();
    String HTTP_req = "";

    while (client.connected() && (millis() - timeout < 2000)) {
        if (client.available()) {
            char c = client.read();
            timeout = millis();

            if (HTTP_req.length() < 100) {
                HTTP_req += c;
            }

            if (c == '\n' && currentLineIsBlank) {
                procesarPeticion(client, HTTP_req);
                break;
            }

            if (c == '\n') {
                currentLineIsBlank = true;
            } else if (c != '\r') {
                currentLineIsBlank = false;
            }
        }
    }

    delay(15);
    client.stop();
}

void MyWebServer::procesarPeticion(EthernetClient& client, String& HTTP_req) {
    if (HTTP_req.indexOf("GET /api/led?status=1") >= 0) {
        _ledEncendido = true;
        Serial.println("LED ENCENDIDO");

        client.println("HTTP/1.1 200 OK");
        client.println("Content-Type: text/plain");
        client.println("Connection: close");
        client.println();
        client.print("OK_ENCENDIDO");
    } else if (HTTP_req.indexOf("GET /api/led?status=0") >= 0) {
        _ledEncendido = false;
        Serial.println("LED APAGADO");

        client.println("HTTP/1.1 200 OK");
        client.println("Content-Type: text/plain");
        client.println("Connection: close");
        client.println();
        client.print("OK_APAGADO");
    } else if (HTTP_req.indexOf("GET /api/estado") >= 0) {
        client.println("HTTP/1.1 200 OK");
        client.println("Content-Type: application/json");
        client.println("Connection: close");
        client.println();

        if (_ledEncendido) {
            client.print("{\"status\":1}");
        } else {
            client.print("{\"status\":0}");
        }
    } else if (HTTP_req.indexOf("GET /styles.css") >= 0) {
        enviarArchivo(client, "/styles.css", "text/css");
    } else if (HTTP_req.indexOf("GET /script.js") >= 0) {
        enviarArchivo(client, "/script.js", "application/javascript");
    } else if (HTTP_req.indexOf("GET / HTTP") >= 0 || HTTP_req.indexOf("GET /index.html") >= 0) {
        enviarArchivo(client, "/index.html", "text/html", true);
    } else {
        client.println("HTTP/1.1 404 Not Found");
        client.println("Content-Type: text/plain");
        client.println("Connection: close");
        client.println();
        client.println("Error 404: Ruta no encontrada.");
    }
}

void MyWebServer::enviarArchivo(EthernetClient& client, const char* path, const char* contentType, bool sendLength) {
    if (!_fs->exists(path)) {
        client.println("HTTP/1.1 404 Not Found");
        client.println("Content-Type: text/plain");
        client.println("Connection: close");
        client.println();
        client.printf("Error 404: Archivo %s no existe.\n", path);
        return;
    }

    File file = _fs->open(path, "r");
    if (!file) {
        client.println("HTTP/1.1 500 Internal Server Error");
        client.println("Connection: close");
        client.println();
        return;
    }

    client.println("HTTP/1.1 200 OK");
    client.print("Content-Type: ");
    client.println(contentType);
    if (sendLength) {
        client.printf("Content-Length: %d\n", file.size());
    }
    client.println("Connection: close");
    client.println();

    uint8_t buffer[64];
    while (file.available()) {
        int bytesLeidos = file.read(buffer, sizeof(buffer));
        client.write(buffer, bytesLeidos);
    }
    file.close();
}
