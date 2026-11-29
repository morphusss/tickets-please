#include "ui/ui_internal.h"

#include "ui/ui_curses.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "ui/ui.h"


#define MIN_ROWS 24
#define MIN_COLS 80

static bool ui_active = false;
static bool colors_enabled = false;

void ui_set_color(int pair) {
  if (colors_enabled) {
    attron(COLOR_PAIR(pair));
  }
}

void ui_clear_color(int pair) {
  if (colors_enabled) {
    attroff(COLOR_PAIR(pair));
  }
}

bool ui_init(void) {
  if (initscr() == NULL) {
    return false;
  }

  ui_active = true;
  atexit(ui_shutdown);
  cbreak();
  noecho();
  keypad(stdscr, TRUE);
  curs_set(0);
#if defined(NCURSES_VERSION) && !defined(PDCURSES) && !defined(__PDCURSES__)
  set_escdelay(25);
#endif

  if (has_colors()) {
    if (start_color() == OK) {
      colors_enabled = true;
      init_pair(UI_PAIR_NORMAL, COLOR_WHITE, COLOR_BLACK);
      init_pair(UI_PAIR_HEADER, COLOR_CYAN, COLOR_BLACK);
      init_pair(UI_PAIR_GOOD, COLOR_GREEN, COLOR_BLACK);
      init_pair(UI_PAIR_BAD, COLOR_RED, COLOR_BLACK);
      init_pair(UI_PAIR_WARN, COLOR_YELLOW, COLOR_BLACK);
    }
  }

  return true;
}

void ui_shutdown(void) {
  if (ui_active) {
    endwin();
    ui_active = false;
  }
}

static bool terminal_fits(void) { return LINES >= MIN_ROWS && COLS >= MIN_COLS; }

static void draw_too_small(void) {
  erase();

  if (LINES > 0) {
    attron(A_BOLD);
    mvaddnstr(0, 0, "Terminal too small", COLS);
    attroff(A_BOLD);
  }
  if (LINES > 2) {
    mvprintw(2, 0, "Need at least %d columns x %d rows.", MIN_COLS, MIN_ROWS);
  }
  if (LINES > 3) {
    mvprintw(3, 0, "Current size: %d columns x %d rows.", COLS, LINES);
  }
  if (LINES > 5) {
    mvaddnstr(5, 0,
              "Resize the terminal to continue, or press Esc to go back.", COLS);
  }

  refresh();
}

/* Returns false only when the player presses Esc while the screen is too small. */
bool ui_wait_for_terminal(void) {
  while (!terminal_fits()) {
    int key;

    draw_too_small();
    key = getch();

    if (key == 27) {
      return false;
    }
  }

  return true;
}

void ui_draw_frame(int y, int x, int height, int width, const char *title) {
  int bottom;
  int right;

  if (height < 2 || width < 2) {
    return;
  }

  bottom = y + height - 1;
  right = x + width - 1;

  mvaddch(y, x, ACS_ULCORNER);
  mvhline(y, x + 1, ACS_HLINE, width - 2);
  mvaddch(y, right, ACS_URCORNER);
  mvvline(y + 1, x, ACS_VLINE, height - 2);
  mvvline(y + 1, right, ACS_VLINE, height - 2);
  mvaddch(bottom, x, ACS_LLCORNER);
  mvhline(bottom, x + 1, ACS_HLINE, width - 2);
  mvaddch(bottom, right, ACS_LRCORNER);

  if (title != NULL && title[0] != '\0' && width > 6) {
    attron(A_BOLD);
    mvaddnstr(y, x + 2, title, width - 4);
    attroff(A_BOLD);
  }
}

void ui_draw_wrapped(int y, int x, int width, int max_lines,
                     const char *text) {
  int line = 0;
  int column = 0;

  if (width <= 0 || max_lines <= 0 || text == NULL) {
    return;
  }

  while (*text != '\0' && line < max_lines) {
    const char *word;
    int length;

    if (*text == '\n') {
      line++;
      column = 0;
      text++;
      continue;
    }

    while (*text == ' ' && column == 0) {
      text++;
    }

    word = text;
    while (*text != '\0' && *text != ' ' && *text != '\n') {
      text++;
    }
    length = (int)(text - word);

    if (column > 0 && column + 1 + length > width) {
      line++;
      column = 0;
      if (line >= max_lines) {
        break;
      }
    }

    if (length > width) {
      length = width;
    }

    mvaddnstr(y + line, x + column, word, length);
    column += length;

    if (*text == ' ') {
      if (column < width) {
        mvaddch(y + line, x + column, ' ');
        column++;
      }
      text++;
    }
  }
}

void ui_draw_centered(int y, const char *text) {
  int x = (COLS - (int)strlen(text)) / 2;
  if (x < 0) {
    x = 0;
  }
  mvaddnstr(y, x, text, COLS - x);
}

void ui_show_message(const char *title, const char *message) {
  while (true) {
    int key;

    if (!ui_wait_for_terminal()) {
      return;
    }

    erase();
    ui_draw_frame(0, 0, LINES, COLS, title);
    ui_draw_wrapped(2, 2, COLS - 4, LINES - 6, message);
    mvaddnstr(LINES - 2, 2, "Press any key to continue.", COLS - 4);
    refresh();

    key = getch();
    if (key == KEY_RESIZE) {
      continue;
    }
    return;
  }
}

bool ui_ask_yes_no(const char *title, const char *message) {
  while (true) {
    int key;

    if (!ui_wait_for_terminal()) {
      return false;
    }

    erase();
    ui_draw_frame(0, 0, LINES, COLS, title);
    ui_draw_wrapped(2, 2, COLS - 4, LINES - 7, message);
    mvaddnstr(LINES - 2, 2, "Y: yes    N or Esc: no", COLS - 4);
    refresh();

    key = getch();
    if (key == KEY_RESIZE) {
      continue;
    }
    if (key == 'y' || key == 'Y') {
      return true;
    }
    if (key == 'n' || key == 'N' || key == 27) {
      return false;
    }
  }
}
