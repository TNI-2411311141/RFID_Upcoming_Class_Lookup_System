idf_component_register(SRCS "main.c" "wifi_sta.c" "class_schedule.c" "http_client_event_handler.c" "student.c" "card.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_wifi
                       REQUIRES nvs_flash
                       REQUIRES esp_http_client
                      )
