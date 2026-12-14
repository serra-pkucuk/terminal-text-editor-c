#include "editor.h"

int insert_line(int index)
{
    if (index < -1) return 0;
    if (freeIdx == MAX_LINES) {
        status("Maksimum satir");
        return 0;
    }
    int i = freeIdx;
    struct node *line = &textbuffer[i];
    if (!prompt("Metin: ", line->statement, MAX_CHARS)) return 0;
    line->prev = index;
    line->next = index == -1 ? head : textbuffer[index].next;
    if (index == -1) head = i;
    else textbuffer[index].next = i;
    if (line->next == -1) tail = i;
    else textbuffer[line->next].prev = i;
    ++freeIdx;
    return 1;
}

int delete_line(int index)
{
    if (index < 0) return 0;
    int prev = textbuffer[index].prev, next = textbuffer[index].next;
    if (prev == -1) head = next;
    else textbuffer[prev].next = next;
    if (next == -1) tail = prev;
    else textbuffer[next].prev = prev;
    return 1;
}
