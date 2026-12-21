#include "card.h"
#include "class_schedule.h"
#include "esp_http_client.h"
#include "http_client.h"
#include "student.h"
#include "wifi_sta.h"

#include "esp_log.h"
#include "nvs_flash.h"

#include <stdint.h>
#include <stdio.h>
#include <sys/param.h>

static const char *TAG = "app_main";

void http_client_err_reinit(esp_http_client_handle_t *http_client_handle,
                            esp_err_t err)
{
	if (!*http_client_handle)
	{
		*http_client_handle =
		    esp_http_client_init(&(esp_http_client_config_t){
		        .url = "http://0.0.0.0",
		        .event_handler = http_client_event_handler,
		        .disable_auto_redirect = true,
		    });
	}
	else if (err != ESP_OK)
	{
		esp_http_client_cleanup(*http_client_handle);
		*http_client_handle =
		    esp_http_client_init(&(esp_http_client_config_t){
		        .url = "http://0.0.0.0",
		        .event_handler = http_client_event_handler,
		        .disable_auto_redirect = true,
		    });
	}
}

void app_main(void)
{
	esp_err_t rc = nvs_flash_init();
	if (rc == ESP_ERR_NVS_NO_FREE_PAGES ||
	    rc == ESP_ERR_NVS_NEW_VERSION_FOUND)
	{
		ESP_ERROR_CHECK(nvs_flash_erase());
		rc = nvs_flash_init();
	}
	ESP_ERROR_CHECK(rc);

	wifi_sta_init();
	struct class_schedule *css;
	esp_http_client_handle_t http_client_handle = NULL;
	http_client_err_reinit(&http_client_handle, ESP_OK);
	for (;;)
	{
		EventBits_t wifi_bits =
		    xEventGroupWaitBits(wifi_sta_event_group,
		                        WIFI_CONNECTED_BIT,
		                        pdFALSE,
		                        pdTRUE,
		                        pdMS_TO_TICKS(3000));
		if (!(wifi_bits & WIFI_CONNECTED_BIT))
		{
			ESP_LOGW(TAG, "WiFi is not connected.");
		}
		http_client_err_reinit(
		    &http_client_handle,
		    rc = card_bind(http_client_handle, 124124124, 2411300041));
		size_t e_cs_cnt;
		http_client_err_reinit(
		    &http_client_handle,
		    rc = class_schedules_get_by_student_id(
		        &css, &e_cs_cnt, http_client_handle, 2411311141));

		for (size_t i = 0; i < e_cs_cnt; ++i)
		{
			ESP_LOGI(TAG,
			         "%s %s %" PRIu8 " %" PRIu32 " %" PRIu32
			         " %s %s",
			         css[i].code,
			         css[i].name,
			         css[i].section,
			         css[i].time_begin,
			         css[i].time_end,
			         css[i].location,
			         css[i].url);
		}
		if (css)
			class_schedules_destroy(css, e_cs_cnt);
		struct student s;
		http_client_err_reinit(
		    &http_client_handle,
		    rc = student_get_by_card_uid(&s, http_client_handle, 0));
		if (rc == ESP_OK)
		{
			ESP_LOGI(TAG, "%" PRIu64 " %s", s.id, s.name);
			student_destroy(&s);
		}
		else
		{
			ESP_LOGW(TAG, "Student is not ok");
		}
		ESP_LOGI(TAG, "%" PRIu32, esp_get_free_heap_size());
		// vTaskDelay(pdMS_TO_TICKS(3000));
	}
	esp_http_client_cleanup(http_client_handle);
}