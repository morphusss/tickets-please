#include "ui/ui.h"

#include <stdbool.h>
#include <stdio.h>

#include "content/content.h"
#include "storage/save.h"
#include "ui/ui_internal.h"

/* Returns false when the player chooses to quit the whole application. */
static bool run_session(GameState *game) {
  SaveStatus summary_status = SAVE_OK;
  char summary_note[240] = "";
  bool summary_ready = false;

  while (true) {
    switch (game->phase) {
    case GAME_PHASE_INSPECTION: {
      UiAction action = ui_run_inspection(game);

      if (action == UI_ACTION_ACCEPT) {
        game_decide(game, true);
      } else if (action == UI_ACTION_REJECT) {
        game_decide(game, false);
      } else if (action == UI_ACTION_MAIN_MENU) {
        return true;
      } else if (action == UI_ACTION_QUIT_GAME) {
        return false;
      }
      break;
    }

    case GAME_PHASE_FEEDBACK:
      ui_run_feedback(game);
      game_advance(game);

      if (game->phase == GAME_PHASE_SHIFT_SUMMARY) {
        summary_status = save_write_default(&game->progress);
        if (summary_status == SAVE_OK) {
          snprintf(summary_note, sizeof summary_note,
                   "Progress saved. Continue will start shift %d.",
                   game->progress.next_shift);
        } else {
          snprintf(summary_note, sizeof summary_note, "SAVE FAILED: %s",
                   save_status_text(summary_status));
        }
        summary_ready = true;
      }
      break;

    case GAME_PHASE_SHIFT_SUMMARY:
      if (!summary_ready) {
        summary_status = SAVE_ERR_WRITE;
        snprintf(summary_note, sizeof summary_note,
                 "The shift summary was reached without a save attempt.");
      }
      ui_run_shift_summary(game, summary_status, summary_note);
      game_advance(game);
      summary_ready = false;
      break;

    default:
      return true;
    }
  }
}

void ui_run(void) {
  ContentLibrary library;
  ContentStatus content_status = content_load_default(&library);
  bool running = true;

  if (content_status != CONTENT_OK) {
    ui_show_message("Content error", content_status_text(content_status));
    return;
  }

  while (running) {
    UiMenuChoice choice = ui_run_main_menu();

    switch (choice) {
    case UI_MENU_NEW_GAME: {
      GameState game;
      bool had_save = save_exists_default();

      if (had_save &&
          !ui_ask_yes_no("New Game",
                         "Start a new game? The existing saved progress will be "
                         "deleted.")) {
        break;
      }

      if (had_save && !save_remove_default()) {
        ui_show_message("New Game",
                        "The old save file could not be removed. New progress "
                        "will be saved over it after the next shift if the file "
                        "becomes writable.");
      }

      game_new(&game, &library);
      if (!run_session(&game)) {
        running = false;
      }
      break;
    }

    case UI_MENU_CONTINUE: {
      GameProgress progress;
      GameState game;
      SaveStatus status = save_read_default(&progress);

      if (status != SAVE_OK) {
        ui_show_message("Continue", save_status_text(status));
        break;
      }

      if (!game_load(&game, &library, &progress)) {
        ui_show_message("Continue",
                        "The saved shift index cannot be used. The file may be "
                        "from an unsupported version.");
        break;
      }

      if (!run_session(&game)) {
        running = false;
      }
      break;
    }

    case UI_MENU_HELP:
      ui_run_help();
      break;

    case UI_MENU_QUIT:
      running = false;
      break;
    }
  }
}
