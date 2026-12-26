#include "class_schedule.h"

#include "esp_http_client.h"

#include "esp_log.h"

static const char *TAG = "class_schedule";

static size_t count_char(const char *s, char c)
{
	size_t cnt = 0;

	while (*s)
	{
		if (*s == c)
			++cnt;
		++s;
	}
	return (cnt);
}

static size_t class_schedules_parse(struct class_schedule **css, char *str)
{
	size_t css_cnt = count_char(str, '\n') - 1;
	*css = malloc(css_cnt * sizeof(**css));
	char *saveptr;
	strtok_r(str, "\r\n", &saveptr);
	for (size_t i = 0; i < css_cnt; ++i)
	{
		str = strtok_r(NULL, "\r\n", &saveptr);
		ESP_LOGV(TAG, "Parsing %s", str);
		if (!str)
			break;
		(*css)[i] = (struct class_schedule){
		    .code = strdup(strsep(&str, ",")),
		    .name = strdup(strsep(&str, ",")),
		    .section = strtoul(strsep(&str, ","), NULL, 10),
		    .time_begin = strtoul(strsep(&str, ","), NULL, 10),
		    .time_end = strtoul(strsep(&str, ","), NULL, 10),
		    .location = strdup(strsep(&str, ",")),
		    .url = strdup(strsep(&str, ",")),
		};
	}
	return (css_cnt);
}

esp_err_t class_schedules_get_by_student_id(
    struct class_schedule **class_schedules, size_t *class_schedules_cnt,
    esp_http_client_handle_t http_client_handle, uint64_t student_id)
{
	*class_schedules_cnt = 0;
	char *uri;
	ESP_LOGD(
	    TAG,
	    "Crafting query for get class schedules from student id: %" PRIu64,
	    student_id);
	// clang-format off
	asprintf(&uri,
	         CONFIG_DB_HTTP_ENDPOINT "/class_schedule_by_student_id.csv?id=%" PRIu64,
	         student_id);
	// clang-format on
	ESP_LOGD(TAG, "Crafted query: %s", uri);
	ESP_LOGD(TAG, "Setting URI: %s", uri);
	esp_http_client_set_url(http_client_handle, uri);
	ESP_LOGD(TAG, "Setting method: GET");
	esp_http_client_set_method(http_client_handle, HTTP_METHOD_GET);

	char *response_buf = malloc(CONFIG_HTTP_CLIENT_MAX_OUTPUT_BUFFER_SIZE);
	ESP_LOGD(TAG, "Setting user data: %p", response_buf);
	esp_http_client_set_user_data(http_client_handle, response_buf);

	ESP_LOGI(TAG, "Performing http request");
	esp_err_t rc = esp_http_client_perform(http_client_handle);
	if (rc == ESP_ERR_HTTP_FETCH_HEADER ||
	    rc == ESP_ERR_HTTP_CONNECTION_CLOSED || rc == ESP_ERR_HTTP_EAGAIN)
	{
		ESP_LOGW(TAG,
		         "Reperforming http connection due to fetch error");
		ESP_LOGV(TAG, "Closing connection");
		esp_http_client_close(http_client_handle);
		ESP_LOGV(TAG, "Reperforming");
		rc = esp_http_client_perform(http_client_handle);
	}
	ESP_LOGV(TAG, "Freeing URI");
	free(uri);

	if (rc == ESP_OK)
	{
		ESP_LOGI(TAG, "HTTP Status = %d",
		         esp_http_client_get_status_code(http_client_handle));
		ESP_LOGV(TAG, "%s", response_buf);
		*class_schedules_cnt =
		    class_schedules_parse(class_schedules, response_buf);
	}
	else
	{
		ESP_LOGE(TAG, "HTTP GET request failed: %s",
		         esp_err_to_name(rc));
		*class_schedules = NULL;
	}

	ESP_LOGV(TAG, "Freeing response");
	free(response_buf);
	return (rc);
}

void class_schedule_destroy(struct class_schedule *class_schedule)
{
	ESP_LOGV(TAG, "Freeing class schedule %s %s %s %s",
	         class_schedule->code, class_schedule->name,
	         class_schedule->location, class_schedule->url);
	free(class_schedule->code);
	free(class_schedule->name);
	free(class_schedule->location);
	free(class_schedule->url);
}

void class_schedules_destroy(struct class_schedule *class_schedules,
                             size_t class_schedules_cnt)
{
	for (size_t i = 0; i < class_schedules_cnt; ++i)
	{
		class_schedule_destroy(&class_schedules[i]);
	}
	ESP_LOGV(TAG, "Freeing class schedules container");
	free(class_schedules);
}
