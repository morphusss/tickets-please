#include "shift.h"

#include <stdio.h>

void shift_route_name(const Shift *shift, char *buffer, size_t buffer_size) {
  if (buffer_size == 0) {
    return;
  }

  snprintf(buffer, buffer_size, "%s - %s", shift->departure_city,
           shift->arrival_city);
}
