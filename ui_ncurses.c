#include "editor.h"

void init_ui(void)
{
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
}

void close_ui(void) { endwin(); }

void status(const char *message)
{
    move(LINES - 2, 0);
    clrtoeol();
    addnstr(message, COLS - 1);
    refresh();
    napms(550);
}

int prompt(const char *label, char *out, int size)
{
    move(LINES - 1, 0);
    clrtoeol();
    addstr(label);
    echo();
    int ok = getnstr(out, size - 1) != ERR;
    noecho();
    return ok;
}

int confirm(const char *question)
{
    move(LINES - 1, 0);
    clrtoeol();
    printw("%s (E/H): ", question);
    int key = getch();
    return key == 'E' || key == 'e';
}

static int position(const char *label)
{
    char buf[12], *end;
    if (!prompt(label, buf, sizeof buf)) return -1;
    long v = strtol(buf, &end, 10);
    return end != buf && !*end && v >= 0 && v <= MAX_LINES ? (int)v : -1;
}

int cursorLine(void)
{
    int n = position("Satir (I: 0 = basa): ");
    if (!n) return -1;
    int i = head;
    while (n > 1 && i != -1) {
        i = textbuffer[i].next;
        --n;
    }
    if (n != 1 || i == -1) {
        status("Gecersiz satir");
        return -2;
    }
    return i;
}

int cursorChar(void) { return position("Sutun (1-39): ") - 1; }
