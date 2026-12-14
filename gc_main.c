/*
 * gc_main.c  —  Kişi 5: Garbage Collection + main() döngüsü
 *
 * GÖREV ÖZETI:
 *   1. garbageCollection(): Silinmiş (erişilemeyen) satırları textbuffer'dan
 *      temizle, geçerli satırları başa kaydır.
 *   2. run_editor(): Kullanıcının komut girdiği ana döngü.
 *   3. main(): Programı başlat, run_editor()'ı çağır, kapat.
 */

#include "editor.h"
#include <ctype.h>

int dirty;

/* ============================================================
 * GLOBAL TANIMLAR (extern'ler editor.h'de bildirildi)
 * ============================================================ */
struct node textbuffer[MAX_LINES];
int head    = -1;   /* Henüz hiç satır yok */
int tail    = -1;
int freeIdx =  0;   /* Buffer'ın başı boş */
int op_count=  0;   /* İşlem sayacı        */
char current_file[256] = {0};


/* ============================================================
 * GARBAGE COLLECTION
 * ============================================================
 *
 * NEDEN GEREKLİ?
 *   delete_line() bir satırı gerçekten silmez; sadece o satıra
 *   giden linkleri koparır. Dolayısıyla textbuffer[] içinde
 *   "ölü" (erişilemeyen) hücreler birikir. Buffer dolunca yeni
 *   satır ekleyemeyiz — GC bu ölü hücreleri temizler.
 *
 * NASIL ÇALIŞIR? (Adım adım)
 *   Adım 1 : Geçici bir dizi (temp[]) oluştur.
 *   Adım 2 : head'den başlayarak link zincirini izle,
 *            geçerli satırları sırayla temp[]'e kopyala.
 *   Adım 3 : temp[]'i textbuffer[]'a geri yaz.
 *   Adım 4 : head, tail, freeIdx ve tüm next/prev linklerini
 *            yeni konumlara göre güncelle.
 *
 * DÖNÜŞ DEĞERİ:
 *   Temizlenen (geri kazanılan) satır sayısı.
 * ============================================================ */
int garbageCollection(void)
{
    /* Geçici depolama — sadece geçerli satırları tutacak */
    struct node temp[MAX_LINES];
    int         valid_count = 0;   /* Kaç geçerli satır bulduk */
    int         freed       = 0;   /* Kaç satır geri kazanıldı */

    /* ---- Adım 1: Geçerli satırları link zincirini izleyerek topla ---- */
    int cur = head;
    while (cur != -1) {
        temp[valid_count] = textbuffer[cur];   /* içeriği kopyala */
        valid_count++;
        cur = textbuffer[cur].next;
    }

    /* Kaç satır geri kazanıldı = eskiden kullanılan alan - şimdi geçerli olan */
    freed = freeIdx - valid_count;
    if (freed < 0) freed = 0;

    /* ---- Adım 2: textbuffer[]'ı temizle ---- */
    for (int i = 0; i < MAX_LINES; i++) {
        memset(textbuffer[i].statement, 0, MAX_CHARS);
        textbuffer[i].next = -1;
        textbuffer[i].prev = -1;
    }

    /* ---- Adım 3: Geçerli satırları sıfırdan başlayarak geri yaz ---- */
    for (int i = 0; i < valid_count; i++) {
        strncpy(textbuffer[i].statement,
                temp[i].statement,
                MAX_CHARS - 1);
        textbuffer[i].statement[MAX_CHARS - 1] = '\0';

        /* prev/next bağlantılarını yeni konumlarına göre kur */
        textbuffer[i].prev = (i > 0)               ? (i - 1) : -1;
        textbuffer[i].next = (i < valid_count - 1) ? (i + 1) : -1;
    }

    /* ---- Adım 4: Global işaretçileri güncelle ---- */
    if (valid_count == 0) {
        head    = -1;
        tail    = -1;
        freeIdx =  0;
    } else {
        head    = 0;
        tail    = valid_count - 1;
        freeIdx = valid_count;   /* Boş alan buradan başlıyor */
    }

    /* İşlem sayacını sıfırla (GC yeni döngü başlıyor) */
    op_count = 0;

    return freed;
}


/* ============================================================
 * YARDIMCI: GC gerekli mi kontrol et, gerekiyorsa çalıştır
 * Bu fonksiyonu insert/delete her çağrıldığında çağırırız.
 * ============================================================ */
static void maybe_gc(void)
{
    /* Buffer tamamen dolduysa VEYA 10 işlem gerçekleştiyse GC başlat */
    if (freeIdx >= MAX_LINES || op_count >= GC_THRESHOLD) {
        int freed = garbageCollection();

        /* Kullanıcıya bilgi ver (ncurses penceresi açıksa) */
        if (freed > 0) {
            mvprintw(LINES - 2, 0,
                     "[ Otomatik GC: %d satır geri kazanıldı ]   ",
                     freed);
            refresh();
            napms(1200);   /* 1.2 saniye göster */
        }
    }
}


/* ============================================================
 * ANA EDITÖR DÖNGÜSÜ
 * ============================================================
 *
 * NASIL ÇALIŞIR?
 *   - Ekran ncurses ile başlatılır.
 *   - Sonsuz bir döngüde kullanıcıdan komut beklenir.
 *   - Girilen komuta göre ilgili fonksiyon çağrılır.
 *   - Q komutuyla döngü kırılır ve program kapanır.
 *
 * KOMUTLAR:
 *   E <dosya>   → edit()
 *   P           → print_text()
 *   I           → insert_line( cursorLine() )
 *   D           → delete_line( cursorLine() )
 *   R           → replace_char( cursorChar(), cursorLine() )
 *   S           → save()
 *   G           → garbageCollection()
 *   Q           → çıkış
 * ============================================================ */
void run_editor(char *initial)
{
    char cmd[300];
    init_ui();
    if (initial) edit(initial);
    print_text();
    while (prompt("> ", cmd, sizeof cmd)) {
        int action = toupper((unsigned char)cmd[0]);
        switch (action) {
        case 'E': {
            char filename[256];
            char *path = cmd + 1;
            while (*path == ' ') ++path;
            if (!*path) {
                if (!prompt("Dosya adi: ", filename, sizeof filename)) break;
                path = filename;
            }
            if (strlen(path) >= sizeof current_file) status("Dosya adi cok uzun");
            else if (*path && (!dirty || confirm("Degisiklikler silinsin mi?"))) edit(path);
            break;
        }
        case 'I':
        case 'D': {
            if (action == 'D' && head == -1) {
                status("Silinecek satir yok");
                break;
            }
            int i = head == -1 ? -1 : cursorLine();
            if (action == 'I' ? insert_line(i) : delete_line(i)) {
                dirty = 1;
                ++op_count;
                maybe_gc();
            }
            break;
        }
        case 'R': {
            int i = cursorLine();
            if (i >= 0) replace_char(cursorChar(), i);
            break;
        }
        case 'S': save(); break;
        case 'G': garbageCollection(); break;
        case 'Q':
            if (confirm("Cikmak istiyor musunuz?")) {
                close_ui();
                return;
            }
            break;
        case 'P': break;
        case 0: continue;
        default: status("Bilinmeyen komut");
        }
        print_text();
    }
    close_ui();
}

int main(int argc, char *argv[])
{
    if (argc > 2 || (argc == 2 && strlen(argv[1]) >= sizeof current_file)) return 1;
    run_editor(argc == 2 ? argv[1] : NULL);
    return 0;
}
