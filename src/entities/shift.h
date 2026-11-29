#ifndef SHIFT_H
#define SHIFT_H

#include <stdbool.h>
#include <stddef.h>

#include "datetime.h"

typedef struct {
  char departure_city[16];
  char arrival_city[16];

  DateTime departure_datetime;
  DateTime arrival_datetime;

  int senior_min_age;
  bool require_student_card;
  bool allow_expired_ticket;

  bool check_departure_datetime;
} Shift;

void shift_route_name(const Shift *shift, char *buffer, size_t buffer_size);

#endif // !
