#include "card.h"
#include "class_schedule.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_http_client.h"
#include "esp_log_level.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/projdefs.h"
#include "freertos/queue.h"
#include "hal/gpio_types.h"
#include "http_client.h"
#include "portmacro.h"
#include "soc/gpio_num.h"
#include "student.h"
#include "wifi_sta.h"

#include "driver/rc522_spi.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "rc522.h"
#include "rc522_picc.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/errno.h>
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

enum http_action
{
	HTTP_BIND_CARD,
	HTTP_GET_CLASS_SCHED,
};

struct http_queue_data
{
	enum http_action action;
	uint32_t card_id;
	uint64_t student_id;
};

struct http_queue_data http_queue_storage[10];
StaticQueue_t xStaticQueueHttpClient;
QueueHandle_t http_client_queue_handle;

esp_http_client_handle_t http_client_handle = NULL;

void task_http_client(void *)
{
	struct http_queue_data data;
	http_client_queue_handle = xQueueCreateStatic(
	    10, sizeof(*http_queue_storage), (uint8_t *)http_queue_storage,
	    &xStaticQueueHttpClient);
	esp_err_t rc;

	http_client_err_reinit(&http_client_handle, ESP_OK);

	while (xQueueReceive(http_client_queue_handle, &data, portMAX_DELAY))
	{
		EventBits_t wifi_bits = xEventGroupWaitBits(
		    wifi_sta_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE,
		    pdMS_TO_TICKS(3000));
		if (!(wifi_bits & WIFI_CONNECTED_BIT))
		{
			ESP_LOGW(TAG, "WiFi is not connected.");
		}

		switch (data.action)
		{

		case HTTP_BIND_CARD:
			ESP_LOGI(TAG, "Binding card %" PRIX32 " to %" PRIu64,
			         data.card_id, data.student_id);
			rc = card_bind(http_client_handle, data.card_id,
			               data.student_id);
			break;

		case HTTP_GET_CLASS_SCHED:
			struct student s;
			rc = student_get_by_card_uid(&s, http_client_handle,
			                             data.card_id);
			if (rc != ESP_OK)
			{
				http_client_err_reinit(&http_client_handle, rc);
				rc = student_get_by_card_uid(
				    &s, http_client_handle, data.card_id);
			}
			if (rc == ESP_OK)
			{
				ESP_LOGI(TAG, "%" PRIu64 " %s", s.id, s.name);
			}
			else
			{
				ESP_LOGW(TAG, "Student is not ok: %s", esp_err_to_name(rc));
				break;
			}

			struct class_schedule *class_schedules;
			size_t class_schedules_cnt;
			rc = class_schedules_get_by_student_id(
			    &class_schedules, &class_schedules_cnt,
			    http_client_handle, s.id);
			if (rc != ESP_OK)
			{
				http_client_err_reinit(&http_client_handle, rc);
				rc = class_schedules_get_by_student_id(
				    &class_schedules, &class_schedules_cnt,
				    http_client_handle, s.id);
			}

			for (size_t i = 0; i < class_schedules_cnt; ++i)
			{
				ESP_LOGI(TAG,
				         "%s %s %" PRIu8 " %" PRIu32 " %" PRIu32
				         " %s %s",
				         class_schedules[i].code,
				         class_schedules[i].name,
				         class_schedules[i].section,
				         class_schedules[i].time_begin,
				         class_schedules[i].time_end,
				         class_schedules[i].location,
				         class_schedules[i].url);
			}
			if (class_schedules)
				class_schedules_destroy(class_schedules,
				                        class_schedules_cnt);
			student_destroy(&s);
			break;

		default:
			ESP_LOGW(TAG, "http_client_queue: %s",
			         strerror(ENOSYS));
			break;
		}
	}
	esp_http_client_cleanup(http_client_handle);
}

static rc522_spi_config_t rc522_spi_config = {
    .host_id = SPI3_HOST,
    .bus_config =
        &(spi_bus_config_t){
            .miso_io_num = GPIO_NUM_25,
            .mosi_io_num = GPIO_NUM_23,
            .sclk_io_num = GPIO_NUM_19,
        },
    .dev_config =
        {
            .spics_io_num = GPIO_NUM_22,
        },
    .rst_io_num = GPIO_NUM_NC,
};

static rc522_driver_handle_t rc522_driver_handle;
static rc522_handle_t rc522_handle;

uint32_t picc_uid_to_uint32(rc522_picc_uid_t uid)
{
	uint32_t sum = 0;

	for (size_t i = 0; i < 4; ++i)
		sum = (sum << 8) | uid.value[i];
	return sum;
}

uint64_t request_student_id_input()
{
	// TODO: user interface to input user id
	return 2411311141;
}

static void on_picc_state_changed(void *arg, esp_event_base_t base,
                                  int32_t event_id, void *data)
{
	rc522_picc_state_changed_event_t *event =
	    (rc522_picc_state_changed_event_t *)data;
	rc522_picc_t *picc = event->picc;

	if (picc->state == RC522_PICC_STATE_ACTIVE)
	{
		ESP_LOGI(TAG, "%X", picc_uid_to_uint32(picc->uid));
		rc522_picc_print(picc);

		struct http_queue_data http_queue_data;
		if (gpio_get_level(GPIO_NUM_17))
		{
			http_queue_data = (struct http_queue_data){
			    .action = HTTP_BIND_CARD,
			    .card_id = picc_uid_to_uint32(picc->uid),
			    .student_id = request_student_id_input(),
			};
		}
		else
		{
			http_queue_data = (struct http_queue_data){
			    .action = HTTP_GET_CLASS_SCHED,
			    .card_id = picc_uid_to_uint32(picc->uid),
			};
		}

		if (xQueueSend(http_client_queue_handle, &http_queue_data, 0) !=
		    pdTRUE)
		{
			ESP_LOGE(TAG, "Cannot send http_queue_data to "
			              "http_client_queue");
		}
	}
	else if (picc->state == RC522_PICC_STATE_IDLE &&
	         event->old_state >= RC522_PICC_STATE_ACTIVE)
	{
		ESP_LOGI(TAG, "Card has been removed");
	}
}

void app_main(void)
{
	esp_err_t rc;

	rc = nvs_flash_init();
	if (rc == ESP_ERR_NVS_NO_FREE_PAGES ||
	    rc == ESP_ERR_NVS_NEW_VERSION_FOUND)
	{
		ESP_ERROR_CHECK(nvs_flash_erase());
		rc = nvs_flash_init();
	}
	ESP_ERROR_CHECK(rc);

	ESP_ERROR_CHECK(gpio_set_direction(GPIO_NUM_17, GPIO_MODE_INPUT));
	ESP_ERROR_CHECK(
	    rc522_spi_create(&rc522_spi_config, &rc522_driver_handle));
	ESP_ERROR_CHECK(rc522_driver_install(rc522_driver_handle));

	ESP_ERROR_CHECK(rc522_create(
	    &(rc522_config_t){.driver = rc522_driver_handle}, &rc522_handle));
	ESP_ERROR_CHECK(rc522_register_events(rc522_handle,
	                                      RC522_EVENT_PICC_STATE_CHANGED,
	                                      on_picc_state_changed, NULL));
	ESP_ERROR_CHECK(rc522_start(rc522_handle));
	esp_log_level_set(TAG, ESP_LOG_VERBOSE);
	esp_log_level_set("card", ESP_LOG_VERBOSE);
	esp_log_level_set("student", ESP_LOG_VERBOSE);
	esp_log_level_set("class_schedule", ESP_LOG_VERBOSE);
	esp_log_level_set("wifi_sta", ESP_LOG_VERBOSE);
	esp_log_level_set("http_client_event_handler", ESP_LOG_VERBOSE);

	wifi_sta_init();
	xTaskCreate(task_http_client, "http_client_task", 8192 * 2, NULL, 0,
	            NULL);
}