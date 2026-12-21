#include "http_client.h"

#include "esp_http_client.h"
#include "esp_log.h"

#include <sys/param.h>

static const char *TAG = "http_client_event_handler";

esp_err_t http_client_event_handler(esp_http_client_event_t *evt)
{
	static char *output_buffer; // Buffer to store response of http request
	                            // from event handler
	static int output_len;      // Stores number of bytes read
	switch (evt->event_id)
	{
	case HTTP_EVENT_ERROR:
		ESP_LOGD(TAG, "HTTP_EVENT_ERROR");
		break;
	case HTTP_EVENT_ON_CONNECTED:
		ESP_LOGD(TAG, "HTTP_EVENT_ON_CONNECTED");
		break;
	case HTTP_EVENT_HEADER_SENT:
		ESP_LOGD(TAG, "HTTP_EVENT_HEADER_SENT");
		break;
	case HTTP_EVENT_ON_HEADER:
		ESP_LOGD(TAG,
		         "HTTP_EVENT_ON_HEADER, key=%s, value=%s",
		         evt->header_key,
		         evt->header_value);
		break;
	case HTTP_EVENT_ON_HEADERS_COMPLETE:
		ESP_LOGD(TAG, "HTTP_EVENT_ON_HEADERS_COMPLETE");
		break;
	case HTTP_EVENT_ON_DATA:
		ESP_LOGD(TAG, "HTTP_EVENT_ON_DATA, len=%d", evt->data_len);
		if (output_len == 0 && evt->user_data)
		{
			memset(evt->user_data,
			       0,
			       CONFIG_HTTP_CLIENT_MAX_OUTPUT_BUFFER_SIZE);
		}
		if (!esp_http_client_is_chunked_response(evt->client))
		{
			break;
		}
		int copy_len = 0;
		if (evt->user_data)
		{
			copy_len =
			    MIN(evt->data_len,
			        (CONFIG_HTTP_CLIENT_MAX_OUTPUT_BUFFER_SIZE -
			         output_len));
			if (copy_len)
			{
				memcpy(evt->user_data + output_len,
				       evt->data,
				       copy_len);
			}
		}
		else
		{
			int content_len =
			    esp_http_client_get_content_length(evt->client);
			if (output_buffer == NULL)
			{
				output_buffer = (char *)calloc(content_len + 1,
				                               sizeof(char));
				output_len = 0;
				if (output_buffer == NULL)
				{
					ESP_LOGE(TAG,
					         "Failed to allocate memory "
					         "for output buffer");
					return ESP_FAIL;
				}
			}
			copy_len =
			    MIN(evt->data_len, (content_len - output_len));
			if (copy_len)
			{
				memcpy(output_buffer + output_len,
				       evt->data,
				       copy_len);
			}
		}
		output_len += copy_len;
		break;
	case HTTP_EVENT_ON_FINISH:
		ESP_LOGD(TAG, "HTTP_EVENT_ON_FINISH");
		if (output_buffer != NULL)
		{
			ESP_LOG_BUFFER_HEX(TAG, output_buffer, output_len);
			free(output_buffer);
			output_buffer = NULL;
		}
		output_len = 0;
		break;
	case HTTP_EVENT_DISCONNECTED:
		ESP_LOGI(TAG, "HTTP_EVENT_DISCONNECTED");
		break;
	case HTTP_EVENT_REDIRECT:
		ESP_LOGD(TAG, "HTTP_EVENT_REDIRECT");
		break;
	default:
		break;
	}
	return ESP_OK;
}
