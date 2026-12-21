#include "student.h"

#include "esp_http_client.h"
#include "esp_log.h"

#include <stdint.h>
#include <string.h>

static const char *TAG = "student";

void student_parse(struct student *s, char *str)
{
	if (!strchrnul(str, '\n'))
		return;
	char *saveptr;
	strtok_r(str, "\r\n", &saveptr);
	str = strtok_r(NULL, "\r\n", &saveptr);
	if (!str)
		return;
	*s = (struct student){
	    .id = strtoull(strsep(&str, ","), NULL, 10),
	    .name = strdup(strsep(&str, ",")),
	};
	return;
}

esp_err_t student_get_by_card_uid(struct student *s,
                                  esp_http_client_handle_t http_client_handle,
                                  uint32_t card_uid)
{
	char *uri;
	// clang-format off
	asprintf(&uri,
	         CONFIG_DB_HTTP_ENDPOINT ".csv?sql=%s%08" PRIx32 "%s",
	         "SELECT%20student.id%2C%20student.name%0A"
		 "FROM%20card%0AJOIN%20student%20ON%20card.student%20%3D%20student.id%0A"
		 "WHERE%20uid%20%3D%20X%27", card_uid, "%27%3B");
	// clang-format on
	esp_http_client_set_url(http_client_handle, uri);
	esp_http_client_set_method(http_client_handle, HTTP_METHOD_GET);

	char *response_buf = malloc(CONFIG_HTTP_CLIENT_MAX_OUTPUT_BUFFER_SIZE);
	esp_http_client_set_user_data(http_client_handle, response_buf);

	esp_err_t rc = esp_http_client_perform(http_client_handle);
	if (rc == ESP_ERR_HTTP_FETCH_HEADER ||
	    rc == ESP_ERR_HTTP_CONNECTION_CLOSED || rc == ESP_ERR_HTTP_EAGAIN)
	{
		esp_http_client_close(http_client_handle);
		rc = esp_http_client_perform(http_client_handle);
	}
	free(uri);

	if (rc == ESP_OK)
	{
		ESP_LOGI(TAG,
		         "HTTP Status = %d",
		         esp_http_client_get_status_code(http_client_handle));
		ESP_LOGV(TAG, "%s", response_buf);
		student_parse(s, response_buf);
	}
	else
	{
		ESP_LOGE(
		    TAG, "HTTP GET request failed: %s", esp_err_to_name(rc));
		s = NULL;
	}

	free(response_buf);
	return (rc);
}

void student_destroy(struct student *s) { free(s->name); }
