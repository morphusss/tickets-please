#include "game/encounter.h"

#include <string.h>

void encounter_begin(EncounterState *state) { memset(state, 0, sizeof *state); }

bool encounter_apply(EncounterState *state, const Passenger *passenger,
                     DialogueOutcome outcome) {
  switch (outcome) {
  case DIALOGUE_NONE:
    return true;

  case DIALOGUE_PRESENT_STUDENT_CARD:
    if (!passenger->has_student_card) {
      return false;
    }
    state->student_card_presented = true;
    return true;

  case DIALOGUE_ADMIT_NO_STUDENT_CARD:
    state->admitted_no_student_card = true;
    return true;

  case DIALOGUE_PRESENT_ID:
    if (!passenger->has_identity_document) {
      return false;
    }
    state->id_presented = true;
    return true;

  case DIALOGUE_ADMIT_NO_ID:
    state->admitted_no_id = true;
    return true;

  case DIALOGUE_ADMIT_WRONG_DEPARTURE:
    state->admitted_wrong_departure = true;
    return true;

  case DIALOGUE_ADMIT_WRONG_ROUTE:
    state->admitted_wrong_route = true;
    return true;

  default:
    return false;
  }
}

bool encounter_inspect_documents(EncounterState *state) {
  bool any_presented = false;

  if (state->student_card_presented) {
    state->student_card_inspected = true;
    any_presented = true;
  }

  if (state->id_presented) {
    state->id_inspected = true;
    any_presented = true;
  }

  return any_presented;
}
