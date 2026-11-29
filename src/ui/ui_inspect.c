#include "ui/ui_internal.h"

#include "ui/ui_curses.h"
#include <stdio.h>
#include <string.h>

#include "content/content.h"
#include "entities/datetime.h"
#include "entities/shift.h"
#include "entities/ticket.h"
#include "game/encounter.h"

void ui_run_rulebook(const GameState *game) {
  const ShiftContent *shift = &game->current_shift;
  char route[100];
  char departure[40];
  char line[160];

  while (true) {
    int key;
    int row;

    if (!ui_wait_for_terminal()) {
      return;
    }

    shift_route_name(&shift->rule, route, sizeof route);
    if (shift->rule.check_departure_datetime) {
      datetime_format(shift->rule.departure_datetime, departure,
                      sizeof departure);
    } else {
      snprintf(departure, sizeof departure, "not checked on this shift");
    }

    erase();
    ui_draw_frame(0, 0, LINES, COLS, "Rulebook");

    ui_set_color(UI_PAIR_HEADER);
    attron(A_BOLD);
    mvprintw(2, 2, "Shift %d rulebook", shift->number);
    attroff(A_BOLD);
    ui_clear_color(UI_PAIR_HEADER);

    ui_draw_wrapped(4, 2, COLS - 4, 3, shift->briefing);

    row = 8;
    snprintf(line, sizeof line, "Route: %s", route);
    mvaddnstr(row++, 2, line, COLS - 4);
    snprintf(line, sizeof line, "Departure: %s", departure);
    mvaddnstr(row++, 2, line, COLS - 4);
    snprintf(line, sizeof line, "Student card: %s",
             shift->rule.require_student_card ? "required for student tickets"
                                              : "not checked on this shift");
    mvaddnstr(row++, 2, line, COLS - 4);
    if (shift->rule.senior_min_age > 0) {
      snprintf(line, sizeof line,
               "Senior rule: identification plus age %d or older",
               shift->rule.senior_min_age);
    } else {
      snprintf(line, sizeof line, "Senior rule: not checked on this shift");
    }
    mvaddnstr(row++, 2, line, COLS - 4);

    row++;
    attron(A_BOLD);
    mvaddnstr(row++, 2, "RULES", COLS - 4);
    attroff(A_BOLD);

    ui_draw_wrapped(row, 2, COLS - 4, LINES - row - 2, shift->rulebook);
    mvaddnstr(LINES - 2, 2, "B or Esc: close rulebook", COLS - 4);
    refresh();

    key = getch();
    if (key == 'b' || key == 'B' || key == 27 || key == '\n' || key == '\r' ||
        key == KEY_ENTER) {
      return;
    }
  }
}

static void run_dialogue(GameState *game, char *last_message,
                         size_t message_size) {
  const PassengerCase *passenger_case =
      &game->current_shift.cases[game->case_index];
  int selected = 0;
  char response[180] = "Choose a question to ask.";
  bool applied_last = true;

  while (true) {
    int key;
    int i;
    int option_top = 9;

    if (!ui_wait_for_terminal()) {
      return;
    }

    erase();
    ui_draw_frame(0, 0, LINES, COLS, "Question the passenger");

    ui_set_color(UI_PAIR_HEADER);
    attron(A_BOLD);
    mvprintw(2, 2, "Passenger: %s", passenger_case->passenger.name);
    attroff(A_BOLD);
    ui_clear_color(UI_PAIR_HEADER);

    ui_draw_wrapped(4, 2, COLS - 4, 3, passenger_case->statement);

    attron(A_BOLD);
    mvaddnstr(8, 2, "Choose a question (Up/Down, number, Enter):", COLS - 4);
    attroff(A_BOLD);

    for (i = 0; i < passenger_case->option_count; i++) {
      if (i == selected) {
        attron(A_REVERSE);
      }
      mvaddnstr(option_top + i, 3, passenger_case->options[i].choice,
                COLS - 6);
      if (i == selected) {
        attroff(A_REVERSE);
      }
    }

    attron(A_BOLD);
    mvaddnstr(option_top + passenger_case->option_count + 2, 2,
              "Passenger says:", COLS - 4);
    attroff(A_BOLD);

    if (!applied_last) {
      ui_set_color(UI_PAIR_WARN);
    }
    ui_draw_wrapped(option_top + passenger_case->option_count + 3, 2, COLS - 4,
                    4, response);
    if (!applied_last) {
      ui_clear_color(UI_PAIR_WARN);
    }

    mvaddnstr(LINES - 2, 2,
              "Up/Down or 1-3: select   Enter: ask   Esc: back to inspection",
              COLS - 4);
    refresh();

    key = getch();

    if (key == KEY_UP || key == 'k' || key == 'K') {
      selected = (selected + passenger_case->option_count - 1) %
                 passenger_case->option_count;
    } else if (key == KEY_DOWN || key == 'j' || key == 'J') {
      selected = (selected + 1) % passenger_case->option_count;
    } else if (key >= '1' && key <= '9') {
      selected = key - '1';
      if (selected >= passenger_case->option_count) {
        continue;
      }
      key = '\n';
    }

    if (key == 27) {
      return;
    }

    if (key == '\n' || key == '\r' || key == KEY_ENTER) {
      const DialogueOption *option = &passenger_case->options[selected];

      applied_last = encounter_apply(&game->encounter,
                                     &passenger_case->passenger,
                                     option->outcome);

      if (applied_last) {
        snprintf(response, sizeof response, "%s", option->response);
      } else {
        snprintf(response, sizeof response,
                 "The passenger cannot show that document.");
      }

      snprintf(last_message, message_size, "%s", response);
    }
  }
}

static void draw_inspection(const GameState *game, const char *notice) {
  const ShiftContent *shift = &game->current_shift;
  const PassengerCase *passenger_case = &shift->cases[game->case_index];
  const EncounterState *encounter = &game->encounter;
  char route[100];
  char departure[40];
  char arrival[40];
  char line[180];
  int left_x = 1;
  int left_width = 46;
  int right_x = left_x + left_width + 1;
  int right_width = COLS - right_x - 1;
  int top_y = 3;
  int top_height = 10;
  int bottom_y = 13;
  int bottom_height = 6;
  int row;

  shift_route_name(&shift->rule, route, sizeof route);
  datetime_format(passenger_case->passenger.ticket.departure_time, departure,
                  sizeof departure);
  datetime_format(passenger_case->passenger.ticket.arrival_time, arrival,
                  sizeof arrival);

  erase();
  ui_draw_frame(0, 0, LINES, COLS, "Tickets, Please");

  ui_set_color(UI_PAIR_HEADER);
  attron(A_BOLD);
  snprintf(line, sizeof line, "Shift %d   Passenger %d/%d   Score: %d",
           game->shift_number, game->case_index + 1, CASES_PER_SHIFT,
           game->progress.score);
  mvaddnstr(1, 2, line, COLS - 4);
  attroff(A_BOLD);
  ui_clear_color(UI_PAIR_HEADER);

  snprintf(line, sizeof line,
           "Overall correct: %d   Overall mistakes: %d",
           game->progress.correct, game->progress.mistakes);
  mvaddnstr(2, 2, line, COLS - 4);

  ui_draw_frame(top_y, left_x, top_height, left_width, "Ticket");
  ui_draw_frame(top_y, right_x, top_height, right_width, "Passenger");
  ui_draw_frame(bottom_y, left_x, bottom_height, left_width,
                "Supporting documents");
  ui_draw_frame(bottom_y, right_x, bottom_height, right_width, "Conversation");

  row = top_y + 1;
  snprintf(line, sizeof line, "Route: %s", passenger_case->passenger.ticket.route);
  mvaddnstr(row++, left_x + 2, line, left_width - 4);
  snprintf(line, sizeof line, "Shift route: %s", route);
  mvaddnstr(row++, left_x + 2, line, left_width - 4);
  snprintf(line, sizeof line, "Departure: %s", departure);
  mvaddnstr(row++, left_x + 2, line, left_width - 4);
  snprintf(line, sizeof line, "Arrival:   %s", arrival);
  mvaddnstr(row++, left_x + 2, line, left_width - 4);
  snprintf(line, sizeof line, "Category:  %s",
           ticket_category_name(passenger_case->passenger.ticket.category));
  mvaddnstr(row++, left_x + 2, line, left_width - 4);
  snprintf(line, sizeof line, "Seat:      %d",
           passenger_case->passenger.ticket.seat_number);
  mvaddnstr(row++, left_x + 2, line, left_width - 4);
  mvaddnstr(row, left_x + 2, "Ticket:    presented", left_width - 4);

  row = top_y + 1;
  snprintf(line, sizeof line, "Name: %s", passenger_case->passenger.name);
  mvaddnstr(row++, right_x + 2, line, right_width - 4);
  if (encounter->id_inspected) {
    snprintf(line, sizeof line, "Age: %d (checked from ID)",
             passenger_case->passenger.age);
  } else if (encounter->id_presented) {
    snprintf(line, sizeof line, "Age: hidden (press D)");
  } else {
    snprintf(line, sizeof line, "Age: not verified");
  }
  mvaddnstr(row++, right_x + 2, line, right_width - 4);
  snprintf(line, sizeof line, "Category: %s",
           ticket_category_name(passenger_case->passenger.ticket.category));
  mvaddnstr(row++, right_x + 2, line, right_width - 4);
  attron(A_BOLD);
  mvaddnstr(row++, right_x + 2, "Statement:", right_width - 4);
  attroff(A_BOLD);
  ui_draw_wrapped(row, right_x + 2, right_width - 4,
                  top_y + top_height - row - 1, passenger_case->statement);

  row = bottom_y + 1;
  mvaddnstr(row++, left_x + 2, "Ticket: presented", left_width - 4);
  if (encounter->student_card_presented) {
    if (encounter->student_card_inspected) {
      snprintf(line, sizeof line, "Student card: checked - valid");
    } else {
      snprintf(line, sizeof line, "Student card: presented (press D)");
    }
  } else {
    snprintf(line, sizeof line, "Student card: not presented");
  }
  mvaddnstr(row++, left_x + 2, line, left_width - 4);

  if (encounter->id_presented) {
    if (encounter->id_inspected) {
      snprintf(line, sizeof line, "Identity: checked - age %d",
               passenger_case->passenger.age);
    } else {
      snprintf(line, sizeof line, "Identity: presented (press D)");
    }
  } else {
    snprintf(line, sizeof line, "Identity: not presented");
  }
  mvaddnstr(row++, left_x + 2, line, left_width - 4);

  if (!encounter->student_card_presented && !encounter->id_presented) {
    mvaddnstr(row, left_x + 2, "Question the passenger with Q.",
              left_width - 4);
  } else {
    mvaddnstr(row, left_x + 2, "D checks details. B opens the rulebook.",
              left_width - 4);
  }

  row = bottom_y + 1;
  if (notice[0] == '\0') {
    ui_draw_wrapped(row, right_x + 2, right_width - 4, bottom_height - 2,
                    "Ask a question with Q. Presented documents appear on the "
                    "left.");
  } else {
    ui_draw_wrapped(row, right_x + 2, right_width - 4, bottom_height - 2,
                    notice);
  }

  if (notice[0] != '\0') {
    mvaddnstr(19, 2, notice, COLS - 4);
  } else {
    mvaddnstr(19, 2,
              "Inspect documents after they are presented; details stay hidden "
              "until then.",
              COLS - 4);
  }

  mvaddnstr(20, 2,
            "A accept   R reject   Q question   D inspect documents   "
            "B rulebook",
            COLS - 4);
  mvaddnstr(21, 2, "Esc: pause", COLS - 4);
}

UiAction ui_run_inspection(GameState *game) {
  char conversation[180] = "";
  char notice[180] = "";

  while (true) {
    int key;

    if (!ui_wait_for_terminal()) {
      return UI_ACTION_MAIN_MENU;
    }

    draw_inspection(game, conversation[0] != '\0' ? conversation : notice);
    refresh();

    key = getch();

    switch (key) {
    case 'a':
    case 'A':
      return UI_ACTION_ACCEPT;
    case 'r':
    case 'R':
      return UI_ACTION_REJECT;
    case 'q':
    case 'Q':
      run_dialogue(game, conversation, sizeof conversation);
      notice[0] = '\0';
      break;
    case 'd':
    case 'D':
      if (encounter_inspect_documents(&game->encounter)) {
        snprintf(notice, sizeof notice,
                 "Document details checked. Verified information is now "
                 "visible.");
      } else {
        snprintf(notice, sizeof notice,
                 "No documents presented yet. Question the passenger first.");
      }
      conversation[0] = '\0';
      break;
    case 'b':
    case 'B':
      ui_run_rulebook(game);
      break;
    case 27: {
      bool pause_open = true;

      while (pause_open) {
        if (!ui_wait_for_terminal()) {
          return UI_ACTION_MAIN_MENU;
        }

        erase();
        ui_draw_frame(0, 0, LINES, COLS, "Paused");
        ui_draw_wrapped(
            2, 2, COLS - 4, 4,
            "This shift has not been saved. Returning to the main menu will "
            "discard the decisions made since the last completed shift.");
        mvaddnstr(8, 4, "R: resume", COLS - 8);
        mvaddnstr(9, 4, "H: help", COLS - 8);
        mvaddnstr(10, 4, "M: main menu (discard current shift)", COLS - 8);
        mvaddnstr(11, 4, "Q: quit game", COLS - 8);
        refresh();

        key = getch();
        switch (key) {
        case 'r':
        case 'R':
        case 27:
          pause_open = false;
          break;
        case 'h':
        case 'H':
          ui_run_help();
          break;
        case 'm':
        case 'M':
          return UI_ACTION_MAIN_MENU;
        case 'q':
        case 'Q':
          return UI_ACTION_QUIT_GAME;
        case KEY_RESIZE:
        default:
          break;
        }
      }
      break;
    }
    case KEY_RESIZE:
    default:
      break;
    }
  }
}
