#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif

#include "content/content.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#endif

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define CONTENT_LINE_SIZE 256
#define CONTENT_VERSION 1

_Static_assert(DIALOGUE_NONE == 0 && DIALOGUE_PRESENT_STUDENT_CARD == 1 &&
                   DIALOGUE_ADMIT_NO_STUDENT_CARD == 2 &&
                   DIALOGUE_PRESENT_ID == 3 && DIALOGUE_ADMIT_NO_ID == 4 &&
                   DIALOGUE_ADMIT_WRONG_DEPARTURE == 5 &&
                   DIALOGUE_ADMIT_WRONG_ROUTE == 6,
               "dialogue keywords must match DialogueOutcome values");

static const char *const DIALOGUE_KEYWORDS[] = {
    "none",
    "present_student",
    "admit_no_student",
    "present_id",
    "admit_no_id",
    "admit_wrong_departure",
    "admit_wrong_route",
};

static const char *const RULE_KEYWORDS[] = {
    "route",
    "departure",
    "student",
    "senior",
};

static const char *skip_spaces_const(const char *text) {
  while (*text != '\0' && isspace((unsigned char)*text)) {
    text++;
  }
  return text;
}

static char *skip_spaces(char *text) {
  return (char *)skip_spaces_const(text);
}

static void trim(char *text) {
  char *start = skip_spaces(text);
  char *end;

  if (*start == '\0') {
    text[0] = '\0';
    return;
  }

  memmove(text, start, strlen(start) + 1);
  end = text + strlen(text);
  while (end > text && isspace((unsigned char)end[-1])) {
    end--;
  }
  *end = '\0';
}

static bool copy_field(char *destination, size_t size, const char *source) {
  size_t length = strlen(source);
  if (length >= size) {
    return false;
  }
  memcpy(destination, source, length + 1);
  return true;
}

static bool parse_int_strict(const char *text, int *value) {
  char *end;
  long parsed;

  if (text == NULL || *text == '\0') {
    return false;
  }

  errno = 0;
  parsed = strtol(text, &end, 10);
  if (errno != 0 || end == text) {
    return false;
  }

  end = skip_spaces(end);
  if (*end != '\0' || parsed < -2147483647L || parsed > 2147483647L) {
    return false;
  }

  *value = (int)parsed;
  return true;
}

static bool add_value(char array[][16], int *count, int maximum,
                      const char *value) {
  if (*count >= maximum) {
    return false;
  }
  return copy_field(array[*count], 16, value) && (++(*count) > 0);
}

static bool add_name(char array[][32], int *count, int maximum,
                     const char *value) {
  if (*count >= maximum) {
    return false;
  }
  return copy_field(array[*count], 32, value) && (++(*count) > 0);
}

static bool add_long_value(char array[][160], int *count, int maximum,
                           const char *value) {
  if (*count >= maximum) {
    return false;
  }
  return copy_field(array[*count], 160, value) && (++(*count) > 0);
}

static int find_keyword(const char *const *keywords, int count,
                        const char *value) {
  int i;
  for (i = 0; i < count; i++) {
    if (strcmp(keywords[i], value) == 0) {
      return i;
    }
  }
  return -1;
}

static bool parse_departure(const char *rest, ContentDeparture *departure) {
  int values[7];
  int i;

  for (i = 0; i < 7; i++) {
    char token[32];
    int used = 0;
    if (sscanf(rest, "%31s %n", token, &used) < 1) {
      return false;
    }
    rest = skip_spaces_const(rest + used);
    if (!parse_int_strict(token, &values[i])) {
      return false;
    }
  }

  departure->departure =
      (DateTime){values[0], values[1], values[2], values[3], values[4]};
  departure->arrival_hour = values[5];
  departure->arrival_minute = values[6];

  if (values[0] < 1900 || values[0] > 9999 || values[1] < 1 ||
      values[1] > 12 || values[2] < 1 || values[2] > 31 ||
      values[3] < 0 || values[3] > 23 || values[4] < 0 || values[4] > 59 ||
      values[5] < 0 || values[5] > 23 || values[6] < 0 || values[6] > 59) {
    return false;
  }

  return values[5] * 60 + values[6] > values[3] * 60 + values[4];
}

static ContentStatus validate_library(const ContentLibrary *library) {
  int i;
  int previous = 0;

  if (library->version != CONTENT_VERSION) {
    return CONTENT_ERR_VERSION;
  }

  if (library->city_count < 2 || library->first_count < 2 ||
      library->last_count < 2 || library->statement_count < 1 ||
      library->departure_count < 1) {
    return CONTENT_ERR_INCOMPLETE;
  }

  for (i = 0; i < 7; i++) {
    if (!library->dialogue_seen[i]) {
      return CONTENT_ERR_INCOMPLETE;
    }
  }

  if (library->rule_shift[CONTENT_RULE_ROUTE] != 1) {
    return CONTENT_ERR_RANGE;
  }

  for (i = 0; i < CONTENT_RULE_COUNT; i++) {
    int shift = library->rule_shift[i];
    if (shift < 1 || shift > MAX_SHIFT_NUMBER) {
      return CONTENT_ERR_RANGE;
    }
    if (shift < previous) {
      return CONTENT_ERR_RANGE;
    }
    previous = shift;
  }

  if (library->senior_min_age < 1 || library->senior_min_age > 120) {
    return CONTENT_ERR_RANGE;
  }

  return CONTENT_OK;
}

ContentStatus content_load(const char *path, ContentLibrary *library) {
  FILE *file;
  char line[CONTENT_LINE_SIZE];
  bool version_seen = false;
  ContentStatus status = CONTENT_OK;

  memset(library, 0, sizeof *library);

  file = fopen(path, "r");
  if (file == NULL) {
    return errno == ENOENT ? CONTENT_ERR_NOT_FOUND : CONTENT_ERR_READ;
  }

  while (fgets(line, sizeof line, file) != NULL) {
    char command[32];
    char *rest;
    int used = 0;

    if (strchr(line, '\n') == NULL && !feof(file)) {
      status = CONTENT_ERR_FORMAT;
      break;
    }

    trim(line);
    if (line[0] == '\0' || line[0] == '#') {
      continue;
    }

    if (sscanf(line, "%31s %n", command, &used) < 1) {
      status = CONTENT_ERR_FORMAT;
      break;
    }
    rest = skip_spaces(line + used);

    if (!version_seen && strcmp(command, "version") != 0) {
      status = CONTENT_ERR_FORMAT;
      break;
    }

    if (strcmp(command, "version") == 0) {
      int version;
      if (version_seen || !parse_int_strict(rest, &version)) {
        status = CONTENT_ERR_FORMAT;
        break;
      }
      library->version = version;
      version_seen = true;
    } else if (strcmp(command, "rule") == 0) {
      char name[32];
      char number[32];
      int index;
      int shift;
      if (sscanf(rest, "%31s %31s", name, number) != 2) {
        status = CONTENT_ERR_FORMAT;
        break;
      }
      index = find_keyword(RULE_KEYWORDS, CONTENT_RULE_COUNT, name);
      if (index < 0 || !parse_int_strict(number, &shift)) {
        status = CONTENT_ERR_FORMAT;
        break;
      }
      library->rule_shift[index] = shift;
    } else if (strcmp(command, "senior_age") == 0) {
      if (!parse_int_strict(rest, &library->senior_min_age)) {
        status = CONTENT_ERR_FORMAT;
        break;
      }
    } else if (strcmp(command, "city") == 0) {
      if (!add_value(library->cities, &library->city_count,
                     CONTENT_MAX_CITIES, rest)) {
        status = CONTENT_ERR_RANGE;
        break;
      }
    } else if (strcmp(command, "first") == 0) {
      if (!add_name(library->first_names, &library->first_count,
                    CONTENT_MAX_FIRST_NAMES, rest)) {
        status = CONTENT_ERR_RANGE;
        break;
      }
    } else if (strcmp(command, "last") == 0) {
      if (!add_name(library->last_names, &library->last_count,
                    CONTENT_MAX_LAST_NAMES, rest)) {
        status = CONTENT_ERR_RANGE;
        break;
      }
    } else if (strcmp(command, "statement") == 0) {
      if (!add_long_value(library->statements, &library->statement_count,
                          CONTENT_MAX_STATEMENTS, rest)) {
        status = CONTENT_ERR_RANGE;
        break;
      }
    } else if (strcmp(command, "departure") == 0) {
      ContentDeparture departure;
      if (library->departure_count >= CONTENT_MAX_DEPARTURES ||
          !parse_departure(rest, &departure)) {
        status = CONTENT_ERR_FORMAT;
        break;
      }
      library->departures[library->departure_count++] = departure;
    } else if (strcmp(command, "dialogue") == 0) {
      char *first_bar = strchr(rest, '|');
      char *second_bar;
      char *question;
      char *response;
      int index;

      if (first_bar == NULL) {
        status = CONTENT_ERR_FORMAT;
        break;
      }
      *first_bar = '\0';
      question = first_bar + 1;
      second_bar = strchr(question, '|');
      if (second_bar == NULL) {
        status = CONTENT_ERR_FORMAT;
        break;
      }
      *second_bar = '\0';
      response = second_bar + 1;

      trim(rest);
      trim(question);
      trim(response);

      index = find_keyword(DIALOGUE_KEYWORDS, 7, rest);
      if (index < 0 || library->dialogue_seen[index] ||
          !copy_field(library->dialogues[index].question, 96, question) ||
          !copy_field(library->dialogues[index].response, 160, response)) {
        status = CONTENT_ERR_FORMAT;
        break;
      }
      library->dialogue_seen[index] = true;
    } else {
      status = CONTENT_ERR_FORMAT;
      break;
    }
  }

  if (ferror(file)) {
    status = CONTENT_ERR_READ;
  }
  fclose(file);

  if (status != CONTENT_OK) {
    return status;
  }

  return validate_library(library);
}

static bool executable_directory(char *buffer, size_t size) {
  char *slash;

  if (size == 0) {
    return false;
  }

#if defined(_WIN32)
  {
    DWORD count = GetModuleFileNameA(NULL, buffer, (DWORD)size);
    char *backslash;

    if (count == 0 || count >= (DWORD)size) {
      return false;
    }
    buffer[count] = '\0';

    slash = strrchr(buffer, '/');
    backslash = strrchr(buffer, '\\');
    if (backslash != NULL && (slash == NULL || backslash > slash)) {
      slash = backslash;
    }
  }
#else
  {
    ssize_t count = readlink("/proc/self/exe", buffer, size - 1);

    if (count < 0) {
      return false;
    }
    buffer[count] = '\0';
    slash = strrchr(buffer, '/');
  }
#endif

  if (slash == NULL) {
    return false;
  }
  if (slash == buffer) {
    buffer[1] = '\0';
  } else {
    *slash = '\0';
  }
  return true;
}

ContentStatus content_load_default(ContentLibrary *library) {
  char exe_dir[PATH_MAX];
  char beside_exe[PATH_MAX + 32];
  char project_root[PATH_MAX + 32];
  const char *candidates[3];
  int count = 0;
  int i;

  candidates[count++] = "content.txt";

  if (executable_directory(exe_dir, sizeof exe_dir)) {
    snprintf(beside_exe, sizeof beside_exe, "%s/content.txt", exe_dir);
    snprintf(project_root, sizeof project_root, "%s/../content.txt", exe_dir);
    candidates[count++] = beside_exe;
    candidates[count++] = project_root;
  }

  for (i = 0; i < count; i++) {
    ContentStatus status = content_load(candidates[i], library);
    if (status != CONTENT_ERR_NOT_FOUND) {
      return status;
    }
  }

  return CONTENT_ERR_NOT_FOUND;
}

const char *content_status_text(ContentStatus status) {
  switch (status) {
  case CONTENT_OK:
    return "Content loaded.";
  case CONTENT_ERR_NOT_FOUND:
    return "content.txt was not found.";
  case CONTENT_ERR_READ:
    return "content.txt could not be read.";
  case CONTENT_ERR_FORMAT:
    return "content.txt has an invalid line.";
  case CONTENT_ERR_VERSION:
    return "content.txt uses an unsupported version.";
  case CONTENT_ERR_RANGE:
    return "content.txt contains a value outside the allowed range.";
  case CONTENT_ERR_INCOMPLETE:
    return "content.txt is missing required data.";
  default:
    return "Unknown content error.";
  }
}
