#ifndef TICKETS_ENCOUNTER_H
#define TICKETS_ENCOUNTER_H

#include <stdbool.h>

#include "entities/passenger.h"

/*
 * A dialogue outcome is what happened in conversation.  It is separate from
 * the final accept/reject decision.  Outcomes only change presentation flags;
 * they never change the passenger's age, ticket category, or document
 * ownership.
 */
typedef enum {
  DIALOGUE_NONE = 0,
  DIALOGUE_PRESENT_STUDENT_CARD,
  DIALOGUE_ADMIT_NO_STUDENT_CARD,
  DIALOGUE_PRESENT_ID,
  DIALOGUE_ADMIT_NO_ID,
  DIALOGUE_ADMIT_WRONG_DEPARTURE,
  DIALOGUE_ADMIT_WRONG_ROUTE
} DialogueOutcome;

/*
 * Presentation is deliberately separate from ownership (Passenger) and from
 * inspection (the *_inspected flags).  A passenger may own a document that the
 * player has not seen yet.
 */
typedef struct {
  bool student_card_presented;
  bool student_card_inspected;
  bool id_presented;
  bool id_inspected;

  bool admitted_no_student_card;
  bool admitted_no_id;
  bool admitted_wrong_departure;
  bool admitted_wrong_route;
} EncounterState;

void encounter_begin(EncounterState *state);

/*
 * Applies one authored dialogue outcome.  Returns false when the passenger
 * cannot perform the action (for example, presenting a card they do not own).
 */
bool encounter_apply(EncounterState *state, const Passenger *passenger,
                     DialogueOutcome outcome);

/* Marks all currently presented documents as inspected. */
bool encounter_inspect_documents(EncounterState *state);

#endif // !TICKETS_ENCOUNTER_H
