#include "datetime.h"

#include <stdio.h>

static const char *const MONTH_NAMES[] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
};

bool datetime_equals(DateTime a, DateTime b) {
  return a.year == b.year && a.month == b.month && a.day == b.day &&
         a.hour == b.hour && a.minute == b.minute;
}

void datetime_format(DateTime value, char *buffer, size_t buffer_size) {
  if (buffer_size == 0) {
    return;
  }

  const char *month = "???";
  if (value.month >= 1 && value.month <= 12) {
    month = MONTH_NAMES[value.month - 1];
  }

  snprintf(buffer, buffer_size, "%02d %s %04d %02d:%02d", value.day, month,
           value.year, value.hour, value.minute);
}
