#include "card.h"

#include "esp_http_client.h"
#include "esp_log.h"

static const char *TAG = "card";

esp_err_t card_bind(esp_http_client_handle_t http_client_handle,
                    uint32_t card_uid,
                    uint64_t student_id)
{
	char *uri;
	asprintf(&uri, CONFIG_DB_HTTP_ENDPOINT "/card_bind");
	esp_http_client_set_url(http_client_handle, uri);
	esp_http_client_set_method(http_client_handle, HTTP_METHOD_POST);
	char *post_data;
	asprintf(&post_data,
	         "uid=X%%27%" PRIx32 "%%27&student=%" PRIu64,
	         card_uid,
	         student_id);
	esp_http_client_set_post_field(
	    http_client_handle, post_data, strlen(post_data));

	esp_err_t rc = esp_http_client_perform(http_client_handle);
	if (rc == ESP_ERR_HTTP_FETCH_HEADER ||
	    rc == ESP_ERR_HTTP_CONNECTION_CLOSED || rc == ESP_ERR_HTTP_EAGAIN)
	{
		esp_http_client_close(http_client_handle);
		rc = esp_http_client_perform(http_client_handle);
	}
	free(uri);
	free(post_data);

	if (rc == ESP_OK)
	{
		ESP_LOGI(TAG,
		         "HTTP Status = %d",
		         esp_http_client_get_status_code(http_client_handle));
	}
	else
	{
		ESP_LOGE(
		    TAG, "HTTP POST request failed: %s", esp_err_to_name(rc));
	}
	return (rc);
}
