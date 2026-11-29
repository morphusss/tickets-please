#ifndef TICKETS_UI_INTERNAL_H
#define TICKETS_UI_INTERNAL_H

#include <stdbool.h>

#include "game/game.h"
#include "storage/save.h"

enum {
  UI_PAIR_NORMAL = 1,
  UI_PAIR_HEADER,
  UI_PAIR_GOOD,
  UI_PAIR_BAD,
  UI_PAIR_WARN
};

typedef enum {
  UI_ACTION_NONE = 0,
  UI_ACTION_ACCEPT,
  UI_ACTION_REJECT,
  UI_ACTION_MAIN_MENU,
  UI_ACTION_QUIT_GAME
} UiAction;

typedef enum {
  UI_MENU_NEW_GAME = 0,
  UI_MENU_CONTINUE,
  UI_MENU_HELP,
  UI_MENU_QUIT
} UiMenuChoice;

void ui_set_color(int pair);
void ui_clear_color(int pair);
bool ui_wait_for_terminal(void);
void ui_draw_frame(int y, int x, int height, int width, const char *title);
void ui_draw_wrapped(int y, int x, int width, int max_lines, const char *text);
void ui_draw_centered(int y, const char *text);
void ui_show_message(const char *title, const char *message);
bool ui_ask_yes_no(const char *title, const char *message);

UiMenuChoice ui_run_main_menu(void);
void ui_run_help(void);

void ui_run_rulebook(const GameState *game);
UiAction ui_run_inspection(GameState *game);

void ui_run_feedback(const GameState *game);
void ui_run_shift_summary(const GameState *game, SaveStatus save_status,
                          const char *save_note);

#endif // !TICKETS_UI_INTERNAL_H
