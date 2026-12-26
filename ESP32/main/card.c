#include "card.h"

#include "esp_http_client.h"
#include "esp_log.h"

static const char *TAG = "card";

esp_err_t card_bind(esp_http_client_handle_t http_client_handle,
                    uint32_t card_uid, uint64_t student_id)
{
	char *uri;
	ESP_LOGD(TAG,
	         "Crafting query for binding card uid %" PRIx32
	         " to student id %" PRIu64,
	         card_uid, student_id);
	asprintf(&uri, CONFIG_DB_HTTP_ENDPOINT "/card_bind");
	ESP_LOGD(TAG, "Crafted query: %s", uri);
	ESP_LOGD(TAG, "Setting URI: %s", uri);
	ESP_ERROR_CHECK(esp_http_client_set_url(http_client_handle, uri));
	ESP_LOGD(TAG, "Setting method: POST");
	ESP_ERROR_CHECK(
	    esp_http_client_set_method(http_client_handle, HTTP_METHOD_POST));
	char *post_data;
	ESP_LOGD(TAG, "Crafting data for POST");
	asprintf(&post_data, "uid=X%%27%" PRIX32 "%%27&student=%" PRIu64,
	         card_uid, student_id);
	ESP_LOGD(TAG, "Crafted data: %s", post_data);
	ESP_LOGD(TAG, "Setting POST field: %s", post_data);
	ESP_ERROR_CHECK(esp_http_client_set_post_field(
	    http_client_handle, post_data, strlen(post_data)));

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
		rc = esp_http_client_perform(http_client_handle);
	}
	ESP_LOGV(TAG, "Freeing URI");
	free(uri);
	ESP_LOGV(TAG, "Freeing POST data");
	free(post_data);

	if (rc == ESP_OK)
	{
		ESP_LOGI(TAG, "HTTP Status = %d",
		         esp_http_client_get_status_code(http_client_handle));
	}
	else
	{
		ESP_LOGE(TAG, "HTTP POST request failed: %s",
		         esp_err_to_name(rc));
	}
	return (rc);
}
