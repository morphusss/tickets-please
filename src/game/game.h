#ifndef TICKETS_GAME_H
#define TICKETS_GAME_H

#include <stdbool.h>

#include "content/content.h"
#include "game/encounter.h"
#include "game/inspection.h"

#define SCORE_CORRECT 100
#define SCORE_MISTAKE 25

/* Progress that is allowed to cross the save-file boundary. */
typedef struct {
  int next_shift; /* 1-based number of the next shift to play */
  int score;
  int correct;
  int mistakes;
} GameProgress;

typedef enum {
  GAME_PHASE_MENU = 0,
  GAME_PHASE_INSPECTION,
  GAME_PHASE_FEEDBACK,
  GAME_PHASE_SHIFT_SUMMARY
} GamePhase;

typedef struct {
  const ContentLibrary *library; /* borrowed; never saved */
  ShiftContent current_shift;    /* regenerated from the library each shift */

  GameProgress progress;

  int shift_number; /* 1-based */
  int case_index;   /* 0-based */
  int shift_correct;
  int shift_mistakes;

  GamePhase phase;
  EncounterState encounter;

  InspectionResult last_result;
  bool last_accept;
  bool last_correct;
  int last_score_delta;
} GameState;

/* Starts a new endless game at shift 1. */
void game_new(GameState *game, const ContentLibrary *library);

/* Continues from validated progress.  Returns false for an unusable index. */
bool game_load(GameState *game, const ContentLibrary *library,
               const GameProgress *progress);

/* Records the player's decision for the current passenger. */
void game_decide(GameState *game, bool accept);

/*
 * Moves from feedback to the next passenger, or from a shift summary to the
 * next generated shift.  Saving is handled by the caller so game logic stays
 * free of file I/O.
 */
void game_advance(GameState *game);

#endif // !TICKETS_GAME_H
