#ifndef TICKETS_UI_CURSES_H
#define TICKETS_UI_CURSES_H

/*
 *   TICKETS_USE_PDCURSES - PDCurses on Windows
 *   TICKETS_USE_NCURSES  - ncurses on Linux or MSYS2
 */
#if defined(TICKETS_USE_PDCURSES)
#if defined(__has_include)
#if __has_include(<pdcurses/curses.h>)
#include <pdcurses/curses.h>
#else
#include <curses.h>
#endif
#else
#include <pdcurses/curses.h>
#endif
#elif defined(TICKETS_USE_NCURSES)
#include <ncurses.h>
#elif defined(_WIN32)
#include <curses.h>
#else
#include <ncurses.h>
#endif


#ifndef KEY_RESIZE
#define KEY_RESIZE (-2)
#endif

#endif // !TICKETS_UI_CURSES_H
