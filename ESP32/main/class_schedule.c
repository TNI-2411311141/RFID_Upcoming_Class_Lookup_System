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

esp_err_t
class_schedules_get_by_student_id(struct class_schedule **css,
                                  size_t *css_cnt,
                                  esp_http_client_handle_t http_client_handle,
                                  uint64_t student_id)
{
	*css_cnt = 0;
	char *uri;
	// clang-format off
	asprintf(&uri,
	         CONFIG_DB_HTTP_ENDPOINT ".csv?sql=%s%" PRIu64 "%s",
	         "SELECT%20code%2Cname%2Csection%2Ctime_begin%2Ctime_end%2Clocation%2Curl%0A"
	         "FROM%20enrollment%0A"
	         "JOIN%20class_schedule%20USING%20(course%2Csection)%0A"
	         "JOIN%20course%20ON%20enrollment.course%20%3D%20course.code%0A"
	         "WHERE%20student%20%3D%20%27", student_id, "%27%3B%0A");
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
		*css_cnt = class_schedules_parse(css, response_buf);
	}
	else
	{
		ESP_LOGE(
		    TAG, "HTTP GET request failed: %s", esp_err_to_name(rc));
		*css = NULL;
	}

	free(response_buf);
	return (rc);
}

void class_schedules_destroy(struct class_schedule *css, size_t css_cnt)
{
	for (size_t i = 0; i < css_cnt; ++i)
	{
		free(css[i].code);
		free(css[i].name);
		free(css[i].location);
		free(css[i].url);
	}
	free(css);
}
