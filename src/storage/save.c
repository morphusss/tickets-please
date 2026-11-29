#include "storage/save.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#if defined(_WIN32)
#include <direct.h>
#include <io.h>
#else
#include <unistd.h>
#endif

static bool read_line(FILE *file, char *buffer, size_t size, bool *eof) {
  *eof = false;

  if (fgets(buffer, (int)size, file) == NULL) {
    *eof = true;
    return false;
  }

  if (strchr(buffer, '\n') == NULL && !feof(file)) {
    return false;
  }

  return true;
}

static bool parse_version(const char *line, int *version) {
  char extra;
  return sscanf(line, "TICKETS_PLEASE_SAVE %d %c", version, &extra) == 1;
}

static bool parse_number(const char *line, const char *name, int *value) {
  char format[32];
  char extra;

  snprintf(format, sizeof format, "%s %%d %%c", name);
  return sscanf(line, format, value, &extra) == 1;
}

static SaveStatus read_failure(FILE *file) {
  bool read_error = (ferror(file) != 0);
  fclose(file);
  return read_error ? SAVE_ERR_READ : SAVE_ERR_FORMAT;
}

static bool progress_in_range(const GameProgress *progress) {
  long decisions =
      (long)progress->correct + (long)progress->mistakes;
  long expected_decisions =
      ((long)progress->next_shift - 1) * CASES_PER_SHIFT;

  if (progress->next_shift < 1 || progress->next_shift > MAX_SHIFT_NUMBER) {
    return false;
  }

  if (progress->score < 0) {
    return false;
  }

  if (progress->correct < 0 || progress->mistakes < 0) {
    return false;
  }

  if (decisions != expected_decisions) {
    return false;
  }

  if ((long)progress->correct * SCORE_CORRECT < progress->score) {
    return false;
  }

  return true;
}

SaveStatus save_write(const char *path, const GameProgress *progress) {
  FILE *file;
  bool ok = true;

  if (!progress_in_range(progress)) {
    return SAVE_ERR_RANGE;
  }

  file = fopen(path, "w");
  if (file == NULL) {
    return SAVE_ERR_WRITE;
  }

  if (fprintf(file, "TICKETS_PLEASE_SAVE %d\n", SAVE_VERSION) < 0) {
    ok = false;
  }
  if (fprintf(file, "next_shift %d\n", progress->next_shift) < 0) {
    ok = false;
  }
  if (fprintf(file, "score %d\n", progress->score) < 0) {
    ok = false;
  }
  if (fprintf(file, "correct %d\n", progress->correct) < 0) {
    ok = false;
  }
  if (fprintf(file, "mistakes %d\n", progress->mistakes) < 0) {
    ok = false;
  }

  if (fflush(file) != 0) {
    ok = false;
  }

  if (fclose(file) != 0) {
    ok = false;
  }

  if (!ok) {
    remove(path);
    return SAVE_ERR_WRITE;
  }

  return SAVE_OK;
}

SaveStatus save_read(const char *path, GameProgress *progress) {
  FILE *file;
  char line[SAVE_LINE_SIZE];
  char extra_line[2];
  bool eof = false;
  int version = 0;
  int next_shift = 0;
  int score = 0;
  int correct = 0;
  int mistakes = 0;

  file = fopen(path, "r");
  if (file == NULL) {
    return errno == ENOENT ? SAVE_ERR_NOT_FOUND : SAVE_ERR_READ;
  }

  if (!read_line(file, line, sizeof line, &eof) ||
      !parse_version(line, &version)) {
    return read_failure(file);
  }

  if (!read_line(file, line, sizeof line, &eof) ||
      !parse_number(line, "next_shift", &next_shift)) {
    return read_failure(file);
  }

  if (!read_line(file, line, sizeof line, &eof) ||
      !parse_number(line, "score", &score)) {
    return read_failure(file);
  }

  if (!read_line(file, line, sizeof line, &eof) ||
      !parse_number(line, "correct", &correct)) {
    return read_failure(file);
  }

  if (!read_line(file, line, sizeof line, &eof) ||
      !parse_number(line, "mistakes", &mistakes)) {
    return read_failure(file);
  }

  if (fgets(extra_line, sizeof extra_line, file) != NULL) {
    fclose(file);
    return SAVE_ERR_FORMAT;
  }

  if (ferror(file)) {
    fclose(file);
    return SAVE_ERR_READ;
  }

  if (fclose(file) != 0) {
    return SAVE_ERR_READ;
  }

  if (version != SAVE_VERSION) {
    return SAVE_ERR_VERSION;
  }

  progress->next_shift = next_shift;
  progress->score = score;
  progress->correct = correct;
  progress->mistakes = mistakes;

  if (!progress_in_range(progress)) {
    return SAVE_ERR_RANGE;
  }

  return SAVE_OK;
}

SaveStatus save_write_default(const GameProgress *progress) {
#if defined(_WIN32)
  struct _stat info;

  if (_stat("saves", &info) != 0) {
    if (_mkdir("saves") != 0) {
      return SAVE_ERR_WRITE;
    }
  } else if ((info.st_mode & _S_IFDIR) == 0) {
    return SAVE_ERR_WRITE;
  }
#else
  struct stat info;

  if (stat("saves", &info) != 0) {
    if (mkdir("saves", 0755) != 0) {
      return SAVE_ERR_WRITE;
    }
  } else if (!S_ISDIR(info.st_mode)) {
    return SAVE_ERR_WRITE;
  }
#endif

  return save_write(SAVE_PATH, progress);
}

SaveStatus save_read_default(GameProgress *progress) {
  return save_read(SAVE_PATH, progress);
}

bool save_exists_default(void) {
#if defined(_WIN32)
  return _access(SAVE_PATH, 0) == 0;
#else
  return access(SAVE_PATH, F_OK) == 0;
#endif
}

bool save_remove_default(void) {
  if (remove(SAVE_PATH) == 0) {
    return true;
  }
  return errno == ENOENT;
}

const char *save_status_text(SaveStatus status) {
  switch (status) {
  case SAVE_OK:
    return "Progress saved.";
  case SAVE_ERR_NOT_FOUND:
    return "No save file was found.";
  case SAVE_ERR_READ:
    return "The save file could not be read.";
  case SAVE_ERR_WRITE:
    return "The save file could not be written.";
  case SAVE_ERR_FORMAT:
    return "The save file is invalid or truncated.";
  case SAVE_ERR_VERSION:
    return "The save file uses an unsupported version.";
  case SAVE_ERR_RANGE:
    return "The save file contains values outside the valid range.";
  default:
    return "Unknown save error.";
  }
}
