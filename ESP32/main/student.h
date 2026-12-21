#ifndef STUDENT_H
#define STUDENT_H

#include "esp_http_client.h"

#include <inttypes.h>

struct student
{
	uint64_t id;
	char *name;
};

esp_err_t student_get_by_card_uid(struct student *s,
                                  esp_http_client_handle_t http_client_handle,
                                  uint32_t card_uid);
void student_destroy(struct student *s);
#endif
