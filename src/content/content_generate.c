#include "content/content.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "game/inspection.h"

static uint32_t hash3(int a, int b, int c) {
  uint32_t x = (uint32_t)a * 2654435761u ^ (uint32_t)b * 2246822519u ^
               (uint32_t)c * 3266489917u;
  x ^= x >> 16;
  x *= 0x7feb352du;
  x ^= x >> 15;
  x *= 0x846ca68bu;
  x ^= x >> 16;
  return x;
}

typedef enum {
  PROBLEM_NONE = 0,
  PROBLEM_ROUTE,
  PROBLEM_DEPARTURE,
  PROBLEM_STUDENT,
  PROBLEM_SENIOR_ID,
  PROBLEM_SENIOR_AGE
} GeneratedProblem;

static void add_case_option(PassengerCase *passenger_case,
                            const ContentLibrary *library,
                            DialogueOutcome outcome) {
  int i;

  if (passenger_case->option_count >= MAX_DIALOGUE_OPTIONS) {
    return;
  }

  for (i = 0; i < passenger_case->option_count; i++) {
    if (passenger_case->options[i].outcome == outcome) {
      return;
    }
  }

  snprintf(passenger_case->options[passenger_case->option_count].choice, 80,
           "%.*s", 79, library->dialogues[outcome].question);
  snprintf(passenger_case->options[passenger_case->option_count].response, 180,
           "%s", library->dialogues[outcome].response);
  passenger_case->options[passenger_case->option_count].outcome = outcome;
  passenger_case->option_count++;
}

static void build_rulebook(ShiftContent *shift, const ContentLibrary *library) {
  const char *departure_text = shift->rule.check_departure_datetime
                                   ? "active"
                                   : "not introduced yet";
  const char *student_text = shift->rule.require_student_card
                                 ? "required for student tickets"
                                 : "not introduced yet";
  const char *senior_text = shift->rule.senior_min_age > 0
                                ? "identification plus minimum age"
                                : "not introduced yet";

  snprintf(shift->rulebook, sizeof shift->rulebook,
           "Generated shift %d.\n"
           "Route: %s - %s.\n"
           "Departure check: %s.\n"
           "Student card: %s.\n"
           "Senior rule: %s.\n"
           "Rules are read from content.txt. When several rules fail, the "
           "first failed rule is the official reason.",
           shift->number, shift->rule.departure_city, shift->rule.arrival_city,
           departure_text, student_text, senior_text);
  (void)library;
}

bool content_generate_shift(const ContentLibrary *library, int shift_number,
                            ShiftContent *out) {
  const ContentDeparture *departure;
  GeneratedProblem problems[5];
  int problem_count = 0;
  int city_a;
  int city_b;
  int case_index;
  char wrong_route[100];

  if (shift_number < 1 || shift_number > MAX_SHIFT_NUMBER || library == NULL ||
      out == NULL) {
    return false;
  }

  memset(out, 0, sizeof *out);
  out->number = shift_number;

  city_a = (int)(hash3(shift_number, 1, 0) % (uint32_t)library->city_count);
  city_b = (int)(hash3(shift_number, 1, 1) %
                 (uint32_t)(library->city_count - 1));
  if (city_b >= city_a) {
    city_b++;
  }

  departure = &library->departures[(shift_number - 1) %
                                   library->departure_count];

  snprintf(out->rule.departure_city, sizeof out->rule.departure_city, "%s",
           library->cities[city_a]);
  snprintf(out->rule.arrival_city, sizeof out->rule.arrival_city, "%s",
           library->cities[city_b]);
  out->rule.departure_datetime = departure->departure;
  out->rule.arrival_datetime = departure->departure;
  out->rule.arrival_datetime.hour = departure->arrival_hour;
  out->rule.arrival_datetime.minute = departure->arrival_minute;

  out->rule.check_departure_datetime =
      shift_number >= library->rule_shift[CONTENT_RULE_DEPARTURE];
  out->rule.require_student_card =
      shift_number >= library->rule_shift[CONTENT_RULE_STUDENT];
  out->rule.senior_min_age =
      shift_number >= library->rule_shift[CONTENT_RULE_SENIOR]
          ? library->senior_min_age
          : 0;
  out->rule.allow_expired_ticket = false;

  snprintf(out->briefing, sizeof out->briefing,
           "Shift %d is generated from content.txt. Three passengers are "
           "waiting.",
           shift_number);
  build_rulebook(out, library);

  if (shift_number >= library->rule_shift[CONTENT_RULE_ROUTE]) {
    problems[problem_count++] = PROBLEM_ROUTE;
  }
  if (out->rule.check_departure_datetime) {
    problems[problem_count++] = PROBLEM_DEPARTURE;
  }
  if (out->rule.require_student_card) {
    problems[problem_count++] = PROBLEM_STUDENT;
  }
  if (out->rule.senior_min_age > 0) {
    problems[problem_count++] = PROBLEM_SENIOR_ID;
    problems[problem_count++] = PROBLEM_SENIOR_AGE;
  }

  snprintf(wrong_route, sizeof wrong_route, "%s - %s",
           out->rule.arrival_city, out->rule.departure_city);

  for (case_index = 0; case_index < CASES_PER_SHIFT; case_index++) {
    PassengerCase *passenger_case = &out->cases[case_index];
    Passenger *passenger = &passenger_case->passenger;
    GeneratedProblem problem = PROBLEM_NONE;
    TicketCategory category;
    InspectionResult result;
    uint32_t seed;
    int age;
    bool has_card;
    bool has_id;

    seed = hash3(shift_number, case_index, 7);
    category = (TicketCategory)(seed % 3);
    age = 20 + (int)(hash3(shift_number, case_index, 8) % 45);
    has_card = (category == STUDENT);
    has_id = (category == SENIOR);

    if (category == STUDENT) {
      age = 18 + (int)(seed % 12);
    } else if (category == SENIOR) {
      age = library->senior_min_age +
            (int)(hash3(shift_number, case_index, 9) % 12);
    }

    shift_route_name(&out->rule, passenger->ticket.route,
                     sizeof passenger->ticket.route);
    passenger->ticket.departure_time = out->rule.departure_datetime;
    passenger->ticket.arrival_time = out->rule.arrival_datetime;
    passenger->ticket.category = category;
    passenger->ticket.seat_number =
        1 + (int)(hash3(shift_number, case_index, 10) % 30);

    snprintf(passenger->name, sizeof passenger->name, "%s %s",
             library->first_names[hash3(shift_number, case_index, 11) %
                                  (uint32_t)library->first_count],
             library->last_names[hash3(shift_number, case_index, 12) %
                                 (uint32_t)library->last_count]);

    if (case_index > 0 && problem_count > 0) {
      problem = problems[hash3(shift_number, case_index, 13) %
                         (uint32_t)problem_count];
    }

    switch (problem) {
    case PROBLEM_ROUTE:
      snprintf(passenger->ticket.route, sizeof passenger->ticket.route, "%s",
               wrong_route);
      break;
    case PROBLEM_DEPARTURE:
      passenger->ticket.departure_time.hour =
          (passenger->ticket.departure_time.hour + 1 +
           (int)(seed % 3)) % 24;
      break;
    case PROBLEM_STUDENT:
      category = STUDENT;
      passenger->ticket.category = STUDENT;
      has_card = false;
      break;
    case PROBLEM_SENIOR_ID:
      category = SENIOR;
      passenger->ticket.category = SENIOR;
      has_id = false;
      age = library->senior_min_age + (int)(seed % 5);
      break;
    case PROBLEM_SENIOR_AGE:
      category = SENIOR;
      passenger->ticket.category = SENIOR;
      has_id = true;
      age = library->senior_min_age - 1;
      break;
    case PROBLEM_NONE:
    default:
      break;
    }

    passenger->age = age;
    passenger->has_student_card = has_card;
    passenger->has_identity_document = has_id;

    snprintf(passenger_case->statement, sizeof passenger_case->statement, "%s",
             library->statements[hash3(shift_number, case_index, 14) %
                                 (uint32_t)library->statement_count]);

    add_case_option(passenger_case, library, DIALOGUE_NONE);
    switch (problem) {
    case PROBLEM_ROUTE:
      add_case_option(passenger_case, library, DIALOGUE_ADMIT_WRONG_ROUTE);
      break;
    case PROBLEM_DEPARTURE:
      add_case_option(passenger_case, library, DIALOGUE_ADMIT_WRONG_DEPARTURE);
      break;
    case PROBLEM_STUDENT:
      add_case_option(passenger_case, library, DIALOGUE_ADMIT_NO_STUDENT_CARD);
      break;
    case PROBLEM_SENIOR_ID:
      add_case_option(passenger_case, library, DIALOGUE_ADMIT_NO_ID);
      break;
    case PROBLEM_SENIOR_AGE:
      add_case_option(passenger_case, library, DIALOGUE_PRESENT_ID);
      break;
    case PROBLEM_NONE:
    default:
      if (category == STUDENT) {
        add_case_option(passenger_case, library,
                        DIALOGUE_PRESENT_STUDENT_CARD);
      } else if (category == SENIOR && has_id) {
        add_case_option(passenger_case, library, DIALOGUE_PRESENT_ID);
      } else if (category == SENIOR) {
        add_case_option(passenger_case, library, DIALOGUE_ADMIT_NO_ID);
      }
      break;
    }

    result = inspect_ticket(passenger, &out->rule);
    if (result == INSPECTION_VALID) {
      snprintf(passenger_case->explanation,
               sizeof passenger_case->explanation,
               "Generated case %d: every active rule is satisfied.",
               case_index + 1);
    } else {
      snprintf(passenger_case->explanation,
               sizeof passenger_case->explanation,
               "%s This is the first failed rule for generated shift %d.",
               inspection_result_rule(result), shift_number);
    }
  }

  return true;
}
