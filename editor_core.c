#include "editor.h"
#include <unistd.h>
#include <sys/stat.h>

static int final_newline = 1;
static int crlf;

void edit(char *filename)
{
    FILE *f = fopen(filename, "rb");
    if (!f) {
        status("Dosya acilamadi");
        return;
    }
    struct node lines[MAX_LINES] = {0};
    int n = 0, len = 0, newline = 1, style = -1;
    int ch;
    while ((ch = fgetc(f)) != EOF) {
        if (n == MAX_LINES || ch == 0) goto invalid;
        int has_cr = ch == '\r';
        if (has_cr) {
            ch = fgetc(f);
            if (ch != '\n') goto invalid;
        }
        newline = ch == '\n';
        if (newline) {
            if (style != -1 && style != has_cr) goto invalid;
            style = has_cr;
            ++n;
            len = 0;
        } else {
            if (len == MAX_CHARS - 1) goto invalid;
            lines[n].statement[len++] = (char)ch;
        }
    }
    if (ferror(f)) goto invalid;
    fclose(f);
    if (len) ++n;
    for (int i = 0; i < n; ++i) {
        lines[i].prev = i - 1;
        lines[i].next = i + 1 < n ? i + 1 : -1;
    }
    memcpy(textbuffer, lines, sizeof lines);
    head = n ? 0 : -1;
    tail = n - 1;
    freeIdx = n;
    op_count = 0;
    crlf = style == 1;
    final_newline = newline;
    strcpy(current_file, filename);
    dirty = 0;
    return;
invalid:
    fclose(f);
    status("Okuma hatasi veya gecersiz metin (100 satir, 39 bayt)");
}

void save(void)
{
    char path[256], tmp[280];
    struct stat st;
    strcpy(path, current_file);
    if (!path[0] && (!prompt("Dosya adi: ", path, sizeof path) || !path[0])) return;
    int exists = lstat(path, &st) == 0;
    if (exists && (!S_ISREG(st.st_mode) || st.st_nlink > 1)) {
        status("Yalnizca normal dosyalar kaydedilebilir");
        return;
    }
    if (exists && !current_file[0] && !confirm("Uzerine yazilsin mi?")) return;
    if (exists && access(path, W_OK)) goto error;
    snprintf(tmp, sizeof tmp, "%s.XXXXXX", path);
    int fd = mkstemp(tmp);
    if (fd < 0) goto error;
    FILE *f = fdopen(fd, "wb");
    if (!f) {
        close(fd);
        unlink(tmp);
        goto error;
    }
    int failed = exists && fchmod(fd, st.st_mode & 0777);
    for (int i = head; i != -1; i = textbuffer[i].next) {
        fputs(textbuffer[i].statement, f);
        if (i != tail || final_newline || !textbuffer[i].statement[0])
            fputs(crlf ? "\r\n" : "\n", f);
    }
    failed |= ferror(f);
    if (fclose(f) || failed || rename(tmp, path)) {
        unlink(tmp);
        goto error;
    }
    strcpy(current_file, path);
    dirty = 0;
    status("Kaydedildi");
    return;
error:
    status("Kayit basarisiz");
}
