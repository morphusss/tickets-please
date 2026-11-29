#include "ui/ui_internal.h"

#include "ui/ui_curses.h"
#include <stdio.h>

#include "game/inspection.h"

void ui_run_feedback(const GameState *game) {
  const PassengerCase *passenger_case =
      &game->current_shift.cases[game->case_index];
  char line[200];
  char score[80];

  while (true) {
    int key;

    if (!ui_wait_for_terminal()) {
      return;
    }

    erase();
    ui_draw_frame(0, 0, LINES, COLS, "Decision feedback");

    ui_set_color(UI_PAIR_HEADER);
    attron(A_BOLD);
    snprintf(line, sizeof line, "Your decision: %s",
             game->last_accept ? "ACCEPT" : "REJECT");
    mvaddnstr(2, 2, line, COLS - 4);
    attroff(A_BOLD);
    ui_clear_color(UI_PAIR_HEADER);

    ui_set_color(game->last_correct ? UI_PAIR_GOOD : UI_PAIR_BAD);
    attron(A_BOLD);
    snprintf(line, sizeof line, "%s",
             game->last_correct ? "CORRECT DECISION" : "INCORRECT DECISION");
    mvaddnstr(3, 2, line, COLS - 4);
    attroff(A_BOLD);
    ui_clear_color(game->last_correct ? UI_PAIR_GOOD : UI_PAIR_BAD);

    snprintf(line, sizeof line, "Actual ticket status: %s",
             inspection_result_title(game->last_result));
    mvaddnstr(5, 2, line, COLS - 4);

    ui_draw_wrapped(6, 2, COLS - 4, 3,
                    inspection_result_rule(game->last_result));

    attron(A_BOLD);
    mvaddnstr(10, 2, "What happened:", COLS - 4);
    attroff(A_BOLD);
    ui_draw_wrapped(11, 2, COLS - 4, 4, passenger_case->explanation);

    if (game->last_score_delta > 0) {
      snprintf(score, sizeof score, "+%d points", game->last_score_delta);
    } else if (game->last_score_delta < 0) {
      snprintf(score, sizeof score, "%d points", game->last_score_delta);
    } else if (game->last_correct) {
      snprintf(score, sizeof score, "0 points");
    } else {
      snprintf(score, sizeof score, "0 points (score cannot go below zero)");
    }
    snprintf(line, sizeof line, "Score change: %s", score);
    mvaddnstr(16, 2, line, COLS - 4);

    mvaddnstr(LINES - 2, 2, "Enter, Space, or Esc: continue", COLS - 4);
    refresh();

    key = getch();
    if (key == '\n' || key == '\r' || key == KEY_ENTER || key == ' ' ||
        key == 27) {
      return;
    }
  }
}

void ui_run_shift_summary(const GameState *game, SaveStatus save_status,
                          const char *save_note) {
  while (true) {
    int key;
    int decisions = game->shift_correct + game->shift_mistakes;

    if (!ui_wait_for_terminal()) {
      return;
    }

    erase();
    ui_draw_frame(0, 0, LINES, COLS, "Shift summary");

    ui_set_color(UI_PAIR_HEADER);
    attron(A_BOLD);
    mvprintw(2, 2, "Shift %d complete", game->shift_number);
    attroff(A_BOLD);
    ui_clear_color(UI_PAIR_HEADER);

    mvprintw(5, 2, "Decisions this shift: %d", decisions);
    ui_set_color(UI_PAIR_GOOD);
    mvprintw(6, 2, "Correct this shift:   %d", game->shift_correct);
    ui_clear_color(UI_PAIR_GOOD);
    ui_set_color(UI_PAIR_BAD);
    mvprintw(7, 2, "Mistakes this shift:  %d", game->shift_mistakes);
    ui_clear_color(UI_PAIR_BAD);
    mvprintw(9, 2, "Total score:           %d", game->progress.score);
    mvprintw(10, 2, "Overall correct:       %d", game->progress.correct);
    mvprintw(11, 2, "Overall mistakes:      %d", game->progress.mistakes);

    if (save_status == SAVE_OK) {
      ui_set_color(UI_PAIR_GOOD);
    } else {
      ui_set_color(UI_PAIR_BAD);
    }
    ui_draw_wrapped(13, 2, COLS - 4, 3, save_note);
    ui_clear_color(save_status == SAVE_OK ? UI_PAIR_GOOD : UI_PAIR_BAD);

    mvprintw(LINES - 2, 2, "Enter, Space, or Esc: continue to shift %d",
             game->progress.next_shift);
    refresh();

    key = getch();
    if (key == '\n' || key == '\r' || key == KEY_ENTER || key == ' ' ||
        key == 27) {
      return;
    }
  }
}
