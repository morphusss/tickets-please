#include "ticket.h"

const char *ticket_category_name(TicketCategory category) {
  switch (category) {
  case STANDARD:
    return "Standard";

  case STUDENT:
    return "Student";

  case SENIOR:
    return "Senior";

  default:
    return "Unknown";
  }
}
