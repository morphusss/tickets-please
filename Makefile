CC ?= cc

ifeq ($(OS),Windows_NT)
  CURSES ?= pdcurses
  EXE := .exe
else
  CURSES ?= ncurses
  EXE :=
endif

ifeq ($(CURSES),pdcurses)
  CURSES_CPPFLAGS := -DTICKETS_USE_PDCURSES
  CURSES_LIB := -lpdcurses
else ifeq ($(CURSES),ncurses)
  CURSES_CPPFLAGS := -DTICKETS_USE_NCURSES
  CURSES_LIB := -lncurses
else
  $(error CURSES must be 'ncurses' or 'pdcurses')
endif

CPPFLAGS := -Isrc $(CURSES_CPPFLAGS)
CFLAGS ?= -std=c17 -Wall -Wextra -Wpedantic
LDLIBS := $(CURSES_LIB)

BUILD := build

LOGIC_SRC := \
	src/entities/datetime.c \
	src/entities/shift.c \
	src/entities/ticket.c \
	src/content/content.c \
	src/content/content_generate.c \
	src/game/encounter.c \
	src/game/game.c \
	src/game/inspection.c \
	src/storage/save.c

APP_SRC := \
	src/main.c \
	src/ui/ui.c \
	src/ui/ui_terminal.c \
	src/ui/ui_menu.c \
	src/ui/ui_inspect.c \
	src/ui/ui_feedback.c

LOGIC_OBJ := $(patsubst src/%.c,$(BUILD)/obj/%.o,$(LOGIC_SRC))
APP_OBJ := $(patsubst src/%.c,$(BUILD)/obj/%.o,$(APP_SRC))

APP := $(BUILD)/tickets-please$(EXE)
DATA := $(BUILD)/content.txt

.PHONY: all run clean

all: $(APP) $(DATA)

$(DATA): content.txt
	@mkdir -p $(dir $@)
	cp $< $@

$(APP): $(APP_OBJ) $(LOGIC_OBJ) $(DATA)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(APP_OBJ) $(LOGIC_OBJ) $(LDLIBS) -o $@

$(BUILD)/obj/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

run: $(APP)
	./$(APP)

clean:
	rm -rf $(BUILD)

-include $(APP_OBJ:.o=.d) $(LOGIC_OBJ:.o=.d)
