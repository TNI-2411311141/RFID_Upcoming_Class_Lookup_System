#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include "esp_http_client.h"

esp_err_t http_client_event_handler(esp_http_client_event_t *evt);
#endif