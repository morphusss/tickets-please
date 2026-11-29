#ifndef TICKETS_INSPECTION_H
#define TICKETS_INSPECTION_H

#include <stdbool.h>

#include "entities/passenger.h"
#include "entities/shift.h"

typedef enum {
  INSPECTION_VALID = 0,
  INSPECTION_WRONG_ROUTE,
  INSPECTION_WRONG_DEPARTURE,
  INSPECTION_MISSING_STUDENT_CARD,
  INSPECTION_MISSING_SENIOR_ID,
  INSPECTION_SENIOR_NOT_ELIGIBLE
} InspectionResult;

/*
 * Checks a passenger's ticket against the rules active for the current shift.
 *
 * Priority when more than one problem exists:
 *   1. wrong route
 *   2. wrong departure date/time
 *   3. missing student card
 *   4. missing senior identification
 *   5. senior age below the shift's minimum
 *
 * The check uses what the passenger actually owns, not what the player has
 * inspected.  Revealing a document can change the player's knowledge, but it
 * never changes the ticket's underlying validity.
 */
InspectionResult inspect_ticket(const Passenger *passenger, const Shift *shift);

const char *inspection_result_title(InspectionResult result);
const char *inspection_result_rule(InspectionResult result);

#endif // !TICKETS_INSPECTION_H
