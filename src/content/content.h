#ifndef TICKETS_CONTENT_H
#define TICKETS_CONTENT_H

#include <stdbool.h>

#include "entities/passenger.h"
#include "entities/shift.h"
#include "game/encounter.h"

#define CASES_PER_SHIFT 3
#define MAX_DIALOGUE_OPTIONS 3
#define MAX_SHIFT_NUMBER 1000000

#define CONTENT_MAX_CITIES 24
#define CONTENT_MAX_FIRST_NAMES 48
#define CONTENT_MAX_LAST_NAMES 48
#define CONTENT_MAX_STATEMENTS 32
#define CONTENT_MAX_DEPARTURES 32

typedef enum {
  CONTENT_OK = 0,
  CONTENT_ERR_NOT_FOUND,
  CONTENT_ERR_READ,
  CONTENT_ERR_FORMAT,
  CONTENT_ERR_VERSION,
  CONTENT_ERR_RANGE,
  CONTENT_ERR_INCOMPLETE
} ContentStatus;

typedef enum {
  CONTENT_RULE_ROUTE = 0,
  CONTENT_RULE_DEPARTURE,
  CONTENT_RULE_STUDENT,
  CONTENT_RULE_SENIOR,
  CONTENT_RULE_COUNT
} ContentRule;

typedef struct {
  DateTime departure;
  int arrival_hour;
  int arrival_minute;
} ContentDeparture;

typedef struct {
  char question[96];
  char response[160];
} ContentDialogue;

typedef struct {
  int version;
  int rule_shift[CONTENT_RULE_COUNT];
  int senior_min_age;

  char cities[CONTENT_MAX_CITIES][16];
  int city_count;

  char first_names[CONTENT_MAX_FIRST_NAMES][32];
  int first_count;

  char last_names[CONTENT_MAX_LAST_NAMES][32];
  int last_count;

  char statements[CONTENT_MAX_STATEMENTS][160];
  int statement_count;

  ContentDeparture departures[CONTENT_MAX_DEPARTURES];
  int departure_count;

  ContentDialogue dialogues[7];
  bool dialogue_seen[7];
} ContentLibrary;

typedef struct {
  char choice[80];
  char response[180];
  DialogueOutcome outcome;
} DialogueOption;

typedef struct {
  Passenger passenger;
  char statement[180];
  char explanation[220];

  DialogueOption options[MAX_DIALOGUE_OPTIONS];
  int option_count;
} PassengerCase;

typedef struct {
  int number;
  Shift rule;
  char briefing[220];
  char rulebook[520];
  PassengerCase cases[CASES_PER_SHIFT];
} ShiftContent;

ContentStatus content_load(const char *path, ContentLibrary *library);
ContentStatus content_load_default(ContentLibrary *library);
const char *content_status_text(ContentStatus status);

bool content_generate_shift(const ContentLibrary *library, int shift_number,
                            ShiftContent *out);

#endif // !TICKETS_CONTENT_H
