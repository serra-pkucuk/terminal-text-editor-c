#include "editor.h"

void replace_char(int col, int index)
{
    if (index < 0) return;
    char *s = textbuffer[index].statement;
    if (col < 0 || (size_t)col >= strlen(s) || (unsigned char)s[col] >= 128) {
        status("Gecersiz sutun veya ASCII disi karakter");
        return;
    }
    char replacement[3];
    if (prompt("Karakter: ", replacement, sizeof replacement) &&
        strlen(replacement) == 1 && (unsigned char)replacement[0] < 128) {
        s[col] = replacement[0];
        dirty = 1;
    }
}

void print_text(void)
{
    erase();
    mvprintw(0, 0, "%s%s | E I D R P S G Q", current_file, dirty ? "*" : "");
    int row = 1, n = 1;
    for (int i = head; i != -1; i = textbuffer[i].next) {
        if (row >= LINES - 2 || row > MAX_VISIBLE) {
            mvprintw(LINES - 2, 0, "Devam: bosluk | Dur: q");
            int key = getch();
            if (key == 'q' || key == 'Q') break;
            erase();
            row = 1;
        }
        mvprintw(row++, 0, "%3d  %.*s", n++, COLS > 6 ? COLS - 6 : 0,
                 textbuffer[i].statement);
    }
    refresh();
}
