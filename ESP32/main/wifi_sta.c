#include "wifi_sta.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif_types.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_wifi_types_generic.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/errno.h>

static const char *TAG = "wifi_sta";

EventGroupHandle_t wifi_sta_event_group;

static int retry_cnt = 0;

static void ip_event_handler(void *arg,
                             esp_event_base_t event_base,
                             int32_t event_id,
                             void *event_data)
{
	assert(event_base == IP_EVENT);
	switch (event_id)
	{
	case IP_EVENT_STA_GOT_IP:
		ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
		ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
		retry_cnt = 0;
		xEventGroupSetBits(wifi_sta_event_group, WIFI_CONNECTED_BIT);
		break;
	default:
		ESP_LOGD(TAG, "%s: %ld", strerror(ENOSYS), event_id);
	}
}

static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
	assert(event_base == WIFI_EVENT);
	switch (event_id)
	{
	case WIFI_EVENT_STA_START:
		esp_wifi_connect();
		break;
	case WIFI_EVENT_STA_DISCONNECTED:
		if (retry_cnt < CONFIG_WIFI_STA_MAXIMUM_RETRY)
		{
			esp_wifi_connect();
			retry_cnt++;
			ESP_LOGI(TAG, "Retry to connect to the AP");
		}
		else
		{
			xEventGroupSetBits(wifi_sta_event_group, WIFI_FAIL_BIT);
			ESP_LOGW(TAG,
			         "Retry for more than %d times, stop retrying "
			         "until xxx requested.",
			         CONFIG_WIFI_STA_MAXIMUM_RETRY);
		}
		break;
	default:
		ESP_LOGD(TAG, "%s: %ld", strerror(ENOSYS), event_id);
	}
}

void wifi_sta_init(void)
{
	wifi_sta_event_group = xEventGroupCreate();
	ESP_ERROR_CHECK(esp_netif_init());
	ESP_ERROR_CHECK(esp_event_loop_create_default());
	esp_netif_create_default_wifi_sta();
	wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
	ESP_ERROR_CHECK(esp_wifi_init(&cfg));
	esp_event_handler_instance_t instance_any_id;
	ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
	                                                    ESP_EVENT_ANY_ID,
	                                                    &wifi_event_handler,
	                                                    NULL,
	                                                    &instance_any_id));
	esp_event_handler_instance_t instance_got_ip;
	ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
	                                                    IP_EVENT_STA_GOT_IP,
	                                                    &ip_event_handler,
	                                                    NULL,
	                                                    &instance_got_ip));

	wifi_config_t wifi_config = {
	    .sta =
	        {
	            .ssid = CONFIG_WIFI_STA_SSID,
	            .password = CONFIG_WIFI_STA_PASS,
	            .threshold.authmode = WIFI_STA_SCAN_AUTH_MODE_THRESHOLD,
	            .sae_pwe_h2e = WIFI_STA_SAE_MODE,
	            .sae_h2e_identifier = WIFI_STA_H2E_IDENTIFIER,
#ifdef CONFIG_WIFI_WPA3_COMPATIBLE_SUPPORT
	            .disable_wpa3_compatible_mode = 0,
#endif
	        },
	};
	ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
	ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
	ESP_ERROR_CHECK(esp_wifi_start());

	EventBits_t bits =
	    xEventGroupWaitBits(wifi_sta_event_group,
	                        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
	                        pdFALSE,
	                        pdFALSE,
	                        portMAX_DELAY);

	if (bits & WIFI_CONNECTED_BIT)
	{
		ESP_LOGI(TAG, "Connected to SSID: %s", CONFIG_WIFI_STA_SSID);
	}
	else if (bits & WIFI_FAIL_BIT)
	{
		ESP_LOGI(
		    TAG, "Failed to connect to SSID: %s", CONFIG_WIFI_STA_SSID);
	}
	else
	{
		ESP_LOGE(TAG, "%s: %lx", strerror(ENOSYS), bits);
	}
}
