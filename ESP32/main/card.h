#ifndef CARD_H
#define CARD_H

#include "esp_err.h"
#include "esp_http_client.h"

#include <inttypes.h>

esp_err_t card_bind(esp_http_client_handle_t http_client_handle,
                    uint32_t card_uid,
                    uint64_t student_id);
#endif