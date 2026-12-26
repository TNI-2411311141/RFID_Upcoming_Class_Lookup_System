#include "student.h"

#include "esp_err.h"
#include "esp_http_client.h"
#include "esp_log.h"

#include <stdint.h>
#include <string.h>

static const char *TAG = "student";

esp_err_t student_parse(struct student *s, char *str)
{
	if (!strchrnul(str, '\n'))
		return ESP_ERR_INVALID_ARG;
	ESP_LOGV(TAG, "Parsing: %s", str);
	char *saveptr;
	strtok_r(str, "\r\n", &saveptr);
	str = strtok_r(NULL, "\r\n", &saveptr);
	if (!str)
		return ESP_ERR_INVALID_ARG;
	*s = (struct student){
	    .id = strtoull(strsep(&str, ","), NULL, 10),
	    .name = strdup(strsep(&str, ",")),
	};
	return ESP_OK;
}

esp_err_t student_get_by_card_uid(struct student *s,
                                  esp_http_client_handle_t http_client_handle,
                                  uint32_t card_uid)
{
	char *uri;
	ESP_LOGD(TAG, "Crafting query for get student from card uid: %" PRIX32,
	         card_uid);
	// clang-format off
	asprintf(&uri,
	         CONFIG_DB_HTTP_ENDPOINT "/student_by_card_uid.csv?uid=X%%27%"PRIX32"%%27", card_uid);
	// clang-format on
	ESP_LOGD(TAG, "Crafted query: %s", uri);
	ESP_LOGD(TAG, "Setting URI: %s", uri);
	ESP_ERROR_CHECK(esp_http_client_set_url(http_client_handle, uri));
	ESP_LOGD(TAG, "Setting method: GET");
	ESP_ERROR_CHECK(
	    esp_http_client_set_method(http_client_handle, HTTP_METHOD_GET));

	char *response_buf = malloc(CONFIG_HTTP_CLIENT_MAX_OUTPUT_BUFFER_SIZE);
	ESP_LOGD(TAG, "Setting user data: %p", response_buf);
	ESP_ERROR_CHECK(
	    esp_http_client_set_user_data(http_client_handle, response_buf));

	ESP_LOGI(TAG, "Performing http request");
	esp_err_t rc = esp_http_client_perform(http_client_handle);
	if (rc == ESP_ERR_HTTP_FETCH_HEADER ||
	    rc == ESP_ERR_HTTP_CONNECTION_CLOSED || rc == ESP_ERR_HTTP_EAGAIN)
	{
		ESP_LOGW(TAG,
		         "Reperforming http connection due to fetch error");
		ESP_LOGV(TAG, "Closing connection");
		ESP_ERROR_CHECK(esp_http_client_close(http_client_handle));
		ESP_LOGV(TAG, "Reperforming");
		ESP_ERROR_CHECK(esp_http_client_perform(http_client_handle));
	}
	ESP_LOGV(TAG, "Freeing URI");
	free(uri);

	if (rc == ESP_OK)
	{
		ESP_LOGI(TAG, "HTTP Status = %d",
		         esp_http_client_get_status_code(http_client_handle));
		ESP_LOGV(TAG, "Parsing response into student struct: %s",
		         response_buf);
		rc = student_parse(s, response_buf);
	}
	else
	{
		ESP_LOGE(TAG, "HTTP GET request failed: %s",
		         esp_err_to_name(rc));
		s = NULL;
	}

	ESP_LOGV(TAG, "Freeing response");
	free(response_buf);
	return (rc);
}

void student_destroy(struct student *s)
{
	ESP_LOGV(TAG, "Freeing student %s", s->name);
	free(s->name);
}
