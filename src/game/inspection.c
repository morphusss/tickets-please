#include "game/inspection.h"

#include <string.h>

InspectionResult inspect_ticket(const Passenger *passenger, const Shift *shift) {
  char expected_route[100];

  shift_route_name(shift, expected_route, sizeof expected_route);

  if (strcmp(passenger->ticket.route, expected_route) != 0) {
    return INSPECTION_WRONG_ROUTE;
  }

  if (shift->check_departure_datetime &&
      !datetime_equals(passenger->ticket.departure_time,
                       shift->departure_datetime)) {
    return INSPECTION_WRONG_DEPARTURE;
  }

  if (passenger->ticket.category == STUDENT && shift->require_student_card &&
      !passenger->has_student_card) {
    return INSPECTION_MISSING_STUDENT_CARD;
  }

  if (passenger->ticket.category == SENIOR && shift->senior_min_age > 0) {
    if (!passenger->has_identity_document) {
      return INSPECTION_MISSING_SENIOR_ID;
    }

    if (passenger->age < shift->senior_min_age) {
      return INSPECTION_SENIOR_NOT_ELIGIBLE;
    }
  }

  return INSPECTION_VALID;
}

const char *inspection_result_title(InspectionResult result) {
  switch (result) {
  case INSPECTION_VALID:
    return "Valid ticket";
  case INSPECTION_WRONG_ROUTE:
    return "Wrong route";
  case INSPECTION_WRONG_DEPARTURE:
    return "Wrong departure";
  case INSPECTION_MISSING_STUDENT_CARD:
    return "Missing student card";
  case INSPECTION_MISSING_SENIOR_ID:
    return "Missing senior identification";
  case INSPECTION_SENIOR_NOT_ELIGIBLE:
    return "Senior age not met";
  default:
    return "Unknown result";
  }
}

const char *inspection_result_rule(InspectionResult result) {
  switch (result) {
  case INSPECTION_VALID:
    return "The route, departure, and any discount conditions are in order.";
  case INSPECTION_WRONG_ROUTE:
    return "A ticket is only valid on the route printed on it.";
  case INSPECTION_WRONG_DEPARTURE:
    return "A ticket is only valid for the departure date and time printed on "
           "it.";
  case INSPECTION_MISSING_STUDENT_CARD:
    return "A student ticket requires the passenger to hold a student card.";
  case INSPECTION_MISSING_SENIOR_ID:
    return "A senior ticket requires the passenger to hold identification.";
  case INSPECTION_SENIOR_NOT_ELIGIBLE:
    return "A senior ticket requires the passenger to meet the shift's minimum "
           "senior age.";
  default:
    return "The rule for this result is unknown.";
  }
}
