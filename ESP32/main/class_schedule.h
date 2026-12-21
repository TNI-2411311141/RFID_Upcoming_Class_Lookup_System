#ifndef CLASS_SCHEDULE_H
#define CLASS_SCHEDULE_H
#include <sys/types.h>

#include "esp_http_client.h"
#include "esp_wifi.h"

struct class_schedule
{
	char *code;
	char *name;
	char *location;
	char *url;
	uint32_t time_begin;
	uint32_t time_end;
	uint8_t section;
};

esp_err_t
class_schedules_get_by_student_id(struct class_schedule **css,
                                  size_t *css_cnt,
                                  esp_http_client_handle_t http_client_handle,
                                  uint64_t student_id);
void class_schedules_destroy(struct class_schedule *css, size_t css_cnt);
#endif