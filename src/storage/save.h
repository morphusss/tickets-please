#ifndef TICKETS_SAVE_H
#define TICKETS_SAVE_H

#include <stdbool.h>

#include "game/game.h"

#define SAVE_PATH "saves/progress.txt"
#define SAVE_VERSION 2
#define SAVE_LINE_SIZE 128

typedef enum {
  SAVE_OK = 0,
  SAVE_ERR_NOT_FOUND,
  SAVE_ERR_READ,
  SAVE_ERR_WRITE,
  SAVE_ERR_FORMAT,
  SAVE_ERR_VERSION,
  SAVE_ERR_RANGE
} SaveStatus;

SaveStatus save_write(const char *path, const GameProgress *progress);
SaveStatus save_read(const char *path, GameProgress *progress);

SaveStatus save_write_default(const GameProgress *progress);
SaveStatus save_read_default(GameProgress *progress);
bool save_exists_default(void);
bool save_remove_default(void);

const char *save_status_text(SaveStatus status);

#endif // !TICKETS_SAVE_H
