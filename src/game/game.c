#include "game/game.h"

#include <string.h>

static void begin_shift(GameState *game, int shift_number) {
  game->shift_number = shift_number;
  game->case_index = 0;
  game->shift_correct = 0;
  game->shift_mistakes = 0;
  game->phase = GAME_PHASE_INSPECTION;
  encounter_begin(&game->encounter);

  if (!content_generate_shift(game->library, shift_number,
                              &game->current_shift)) {
    game->current_shift.number = shift_number;
  }
}

void game_new(GameState *game, const ContentLibrary *library) {
  memset(game, 0, sizeof *game);

  game->library = library;
  game->progress.next_shift = 1;
  game->progress.score = 0;
  game->progress.correct = 0;
  game->progress.mistakes = 0;

  begin_shift(game, 1);
}

bool game_load(GameState *game, const ContentLibrary *library,
               const GameProgress *progress) {
  if (progress->next_shift < 1 || progress->next_shift > MAX_SHIFT_NUMBER) {
    return false;
  }

  memset(game, 0, sizeof *game);
  game->library = library;
  game->progress = *progress;

  begin_shift(game, progress->next_shift);
  return true;
}

void game_decide(GameState *game, bool accept) {
  const PassengerCase *passenger_case;
  InspectionResult actual;
  bool should_accept;
  int old_score;

  if (game->phase != GAME_PHASE_INSPECTION) {
    return;
  }

  passenger_case = &game->current_shift.cases[game->case_index];
  actual = inspect_ticket(&passenger_case->passenger, &game->current_shift.rule);
  should_accept = (actual == INSPECTION_VALID);

  game->last_result = actual;
  game->last_accept = accept;
  game->last_correct = (accept == should_accept);
  game->last_score_delta = 0;

  old_score = game->progress.score;

  if (game->last_correct) {
    game->progress.score += SCORE_CORRECT;
    game->progress.correct++;
    game->shift_correct++;
  } else {
    game->progress.score -= SCORE_MISTAKE;
    if (game->progress.score < 0) {
      game->progress.score = 0;
    }
    game->progress.mistakes++;
    game->shift_mistakes++;
  }

  game->last_score_delta = game->progress.score - old_score;
  game->phase = GAME_PHASE_FEEDBACK;
}

void game_advance(GameState *game) {
  if (game->phase == GAME_PHASE_FEEDBACK) {
    if (game->case_index + 1 < CASES_PER_SHIFT) {
      game->case_index++;
      encounter_begin(&game->encounter);
      game->phase = GAME_PHASE_INSPECTION;
      return;
    }

    game->progress.next_shift = game->shift_number + 1;
    game->phase = GAME_PHASE_SHIFT_SUMMARY;
    return;
  }

  if (game->phase == GAME_PHASE_SHIFT_SUMMARY) {
    begin_shift(game, game->progress.next_shift);
  }
}
