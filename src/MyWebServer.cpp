#include "MyWebServer.h"

MyWebServer::MyWebServer(uint16_t port, fs::FS &fileSystem)
    : _server_handle(NULL), _fs(&fileSystem), _ledEncendido(true), _port(port) {}

bool MyWebServer::begin(const char* cert, size_t cert_len, const char* key, size_t key_len) {
    httpd_ssl_config_t conf = HTTPD_SSL_CONFIG_DEFAULT();
    conf.httpd.global_user_ctx = this;
    conf.cacert_pem = (const uint8_t*)cert;
    conf.cacert_len = cert_len;
    conf.prvtkey_pem = (const uint8_t*)key;
    conf.prvtkey_len = key_len;
    conf.port_secure = _port;

    if (httpd_ssl_start(&_server_handle, &conf) != ESP_OK) {
        Serial.println("Error al iniciar servidor HTTPS");
        return false;
    }

    httpd_uri_t uriLed = {};
    uriLed.uri = "/api/led";
    uriLed.method = HTTP_GET;
    uriLed.handler = handlerLed;
    httpd_register_uri_handler(_server_handle, &uriLed);

    httpd_uri_t uriEstado = {};
    uriEstado.uri = "/api/estado";
    uriEstado.method = HTTP_GET;
    uriEstado.handler = handlerEstado;
    httpd_register_uri_handler(_server_handle, &uriEstado);

    httpd_uri_t uriRoot = {};
    uriRoot.uri = "/";
    uriRoot.method = HTTP_GET;
    uriRoot.handler = handlerFile;
    httpd_register_uri_handler(_server_handle, &uriRoot);

    httpd_uri_t uriIndex = {};
    uriIndex.uri = "/index.html";
    uriIndex.method = HTTP_GET;
    uriIndex.handler = handlerFile;
    httpd_register_uri_handler(_server_handle, &uriIndex);

    httpd_uri_t uriCss = {};
    uriCss.uri = "/styles.css";
    uriCss.method = HTTP_GET;
    uriCss.handler = handlerFile;
    httpd_register_uri_handler(_server_handle, &uriCss);

    httpd_uri_t uriJs = {};
    uriJs.uri = "/script.js";
    uriJs.method = HTTP_GET;
    uriJs.handler = handlerFile;
    httpd_register_uri_handler(_server_handle, &uriJs);

    Serial.printf("Servidor HTTPS listo en puerto %d\n", _port);
    return true;
}

esp_err_t MyWebServer::handlerLed(httpd_req_t *req) {
    MyWebServer* self = (MyWebServer*)httpd_get_global_user_ctx(req->handle);
    char query[64] = {0};
    char status[4] = {0};

    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        httpd_query_key_value(query, "status", status, sizeof(status));
    }

    self->_ledEncendido = (status[0] == '1');

    httpd_resp_set_type(req, "text/plain");
    if (self->_ledEncendido) {
        httpd_resp_sendstr(req, "OK_ENCENDIDO");
        Serial.println("HTTPS: LED ENCENDIDO");
    } else {
        httpd_resp_sendstr(req, "OK_APAGADO");
        Serial.println("HTTPS: LED APAGADO");
    }
    return ESP_OK;
}

esp_err_t MyWebServer::handlerEstado(httpd_req_t *req) {
    MyWebServer* self = (MyWebServer*)httpd_get_global_user_ctx(req->handle);

    httpd_resp_set_type(req, "application/json");
    if (self->_ledEncendido) {
        httpd_resp_sendstr(req, "{\"status\":1}");
    } else {
        httpd_resp_sendstr(req, "{\"status\":0}");
    }
    return ESP_OK;
}

esp_err_t MyWebServer::handlerFile(httpd_req_t *req) {
    MyWebServer* self = (MyWebServer*)httpd_get_global_user_ctx(req->handle);

    const char* path = req->uri;
    if (strcmp(path, "/") == 0) {
        path = "/index.html";
    }

    File file = self->_fs->open(path, "r");
    if (!file) {
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }

    if (strstr(path, ".css")) {
        httpd_resp_set_type(req, "text/css");
    } else if (strstr(path, ".js")) {
        httpd_resp_set_type(req, "application/javascript");
    } else {
        httpd_resp_set_type(req, "text/html");
    }

    size_t size = file.size();
    uint8_t* buf = (uint8_t*)malloc(size);
    if (!buf) {
        file.close();
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    file.read(buf, size);
    httpd_resp_send(req, (const char*)buf, size);
    free(buf);
    file.close();

    return ESP_OK;
}
