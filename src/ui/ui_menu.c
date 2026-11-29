#include "ui/ui_internal.h"

#include "ui/ui_curses.h"

#include "storage/save.h"

UiMenuChoice ui_run_main_menu(void) {
  static const char *const items[] = {"New Game", "Continue", "Help", "Quit"};
  int selected = 0;

  while (true) {
    int key;
    int i;

    if (!ui_wait_for_terminal()) {
      return UI_MENU_QUIT;
    }

    erase();
    ui_draw_frame(0, 0, LINES, COLS, "Tickets, Please");

    ui_set_color(UI_PAIR_HEADER);
    attron(A_BOLD);
    ui_draw_centered(2, "TICKETS, PLEASE");
    attroff(A_BOLD);
    ui_clear_color(UI_PAIR_HEADER);
    ui_draw_centered(3, "A terminal ticket inspection game");
    ui_draw_centered(5, "Main menu");

    for (i = 0; i < 4; i++) {
      int x = COLS / 2 - 14;

      if (i == selected) {
        attron(A_REVERSE);
      }
      mvprintw(8 + i, x, "%c %d. %s", i == selected ? '>' : ' ', i + 1,
               items[i]);
      if (i == selected) {
        attroff(A_REVERSE);
      }
    }

    ui_draw_centered(14, save_exists_default()
                             ? "A save file is available."
                             : "No save file found. Start a new game.");

    ui_draw_wrapped(16, 2, COLS - 4, 3,
                    "Read each ticket, question the passenger, inspect presented "
                    "documents, and consult the rulebook before deciding.");

    mvaddnstr(LINES - 2, 2,
              "Up/Down or 1-4: select   Enter: choose   N/C/H/Q: shortcut   "
              "Esc: quit",
              COLS - 4);
    refresh();

    key = getch();
    switch (key) {
    case KEY_UP:
    case 'k':
    case 'K':
      selected = (selected + 3) % 4;
      break;
    case KEY_DOWN:
    case 'j':
    case 'J':
      selected = (selected + 1) % 4;
      break;
    case '1':
      selected = 0;
      break;
    case '2':
      selected = 1;
      break;
    case '3':
      selected = 2;
      break;
    case '4':
      selected = 3;
      break;
    case '\n':
    case '\r':
    case KEY_ENTER:
      return (UiMenuChoice)selected;
    case 'n':
    case 'N':
      return UI_MENU_NEW_GAME;
    case 'c':
    case 'C':
      return UI_MENU_CONTINUE;
    case 'h':
    case 'H':
      return UI_MENU_HELP;
    case 'q':
    case 'Q':
    case 27:
      return UI_MENU_QUIT;
    case KEY_RESIZE:
    default:
      break;
    }
  }
}

void ui_run_help(void) {
  static const char *const help_text =
      "GOAL\n"
      "You inspect three passengers on every shift. Read the ticket, question "
      "the passenger (Q), inspect presented documents (D), and check the "
      "rulebook (B). Then accept (A) or reject (R).\n\n"
      "ENDLESS GENERATED GAME\n"
      "Names, cities, dates, dialogue, and rule unlock shifts come from "
      "content.txt. Passengers are generated deterministically, so the game "
      "can continue indefinitely.\n\n"
      "CONTROLS\n"
      "A accept   R reject   Q question   D inspect documents   B rulebook\n"
      "Esc pause. In menus: Up/Down or numbers select, Enter chooses, Esc "
      "backs.\n\n"
      "SCORING\n"
      "Correct +100. Mistake -25. Score never drops below 0.\n\n"
      "SAVING\n"
      "Progress saves after each completed shift; mid-shift progress is not "
      "saved.";

  while (true) {
    int key;

    if (!ui_wait_for_terminal()) {
      return;
    }

    erase();
    ui_draw_frame(0, 0, LINES, COLS, "Help");
    ui_draw_wrapped(2, 2, COLS - 4, LINES - 5, help_text);
    mvaddnstr(LINES - 2, 2, "Press any key to return.", COLS - 4);
    refresh();

    key = getch();
    if (key != KEY_RESIZE) {
      return;
    }
  }
}
