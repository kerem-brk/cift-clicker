// Cift Clicker - cok konumlu, hafif auto clicker (saf Win32)
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "diller.h"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define MAGIC 0x43434C4B            // kendi tiklamalarimizi tanimak icin
#define WM_DONE   (WM_APP + 1)
#define WM_PICKED (WM_APP + 2)
#define WM_TRIG   (WM_APP + 3)
#define HK_TOGGLE 1
#define HK_ESC    2

#ifdef TEST                         // acik olan asil uygulamayla cakismadan denemek icin
#define APPID L"CiftClickerTest"
#else
#define APPID L"CiftClicker"
#endif

enum { MODE_CURSOR, MODE_SEQ, MODE_TRIGGER };

enum {
    ID_HOUR = 100, ID_MIN, ID_SEC, ID_MS, ID_RND, ID_RNDMS,
    ID_BTN, ID_TYPE, ID_REPN, ID_REPCOUNT, ID_REPINF,
    ID_MCUR, ID_MLIST, ID_MTRIG,
    ID_LIST, ID_ADD, ID_CHANGE, ID_DEL,
    ID_DELAY, ID_RADIUS, ID_RESTORE,
    ID_HOTKEY, ID_START, ID_STOP, ID_STATUS, ID_HINT, ID_REPUNIT, ID_LANG,
    ID_SPOTBOX, ID_ALL, ID_PROF, ID_PNEW, ID_PREN, ID_PDEL, ID_PNAME,
    ID_GAME, ID_HOLD, ID_UP, ID_DOWN
};

// Kontrolun hangi calisma seklinde gorunecegi: 1 << MODE_...
#define M_CUR  (1 << MODE_CURSOR)
#define M_SEQ  (1 << MODE_SEQ)
#define M_TRIG (1 << MODE_TRIGGER)
#define M_LIST (M_SEQ | M_TRIG)
#define M_TIME (M_CUR | M_SEQ)
#define M_ALL  (M_CUR | M_SEQ | M_TRIG)

typedef struct { int show; const wchar_t *cls, *text; DWORD style; int id, x, y, w, h; } Ctl;

#define EDITN  WS_TABSTOP | WS_BORDER | ES_RIGHT | ES_AUTOHSCROLL | ES_NUMBER
#define RADIO  BS_AUTORADIOBUTTON
#define CHECK  WS_TABSTOP | BS_AUTOCHECKBOX
#define COMBO  WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL
#define CLIENT_W 444
#define CLIENT_H 580
#define MAXPT 100
#define MAXPROF 30
#define NAMELEN 32                  // profil adi, sondaki 0 dahil
#define MAXWAIT 3600000

static const Ctl ctls[] = {
    { M_ALL, L"STATIC", L"Profil:", 0, 0, 12, 13, 46, 18 },
    { M_ALL, L"COMBOBOX", L"", COMBO | WS_GROUP, ID_PROF, 60, 9, 132, 300 },
    { 0, L"EDIT", L"", WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, ID_PNAME, 60, 9, 132, 23 },
    { M_ALL, L"BUTTON", L"Yeni", WS_TABSTOP, ID_PNEW, 196, 8, 68, 25 },
    { M_ALL, L"BUTTON", L"Adını değiştir", WS_TABSTOP, ID_PREN, 268, 8, 88, 25 },
    { M_ALL, L"BUTTON", L"Sil", WS_TABSTOP, ID_PDEL, 360, 8, 76, 25 },

    { M_ALL, L"BUTTON", L"Nereye tıklasın?", BS_GROUPBOX, 0, 8, 38, 428, 196 },
    { M_ALL, L"BUTTON", L"Farenin olduğu yere", RADIO | WS_GROUP | WS_TABSTOP, ID_MCUR, 20, 59, 160, 20 },
    { M_ALL, L"BUTTON", L"Seçtiğim yerlere", RADIO, ID_MLIST, 200, 59, 160, 20 },
    { M_CUR, L"STATIC", L"Fareyi tıklanacak yere götür, sonra kısayola bas.\nProgram, farenin o an durduğu yere tıklar.", 0, 0, 20, 94, 404, 40 },
    { M_LIST, L"BUTTON", L"1'e ben tıklayacağım, gerisine program tıklasın", CHECK | WS_GROUP, ID_MTRIG, 20, 83, 404, 20 },
    { M_LIST, L"LISTBOX", L"", WS_TABSTOP | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_USETABSTOPS, ID_LIST, 20, 109, 276, 88 },
    { M_LIST, L"BUTTON", L"Yer ekle", WS_TABSTOP, ID_ADD, 304, 108, 120, 28 },
    { M_LIST, L"BUTTON", L"Yerini değiştir", WS_TABSTOP, ID_CHANGE, 304, 139, 120, 28 },
    { M_LIST, L"BUTTON", L"Sil", WS_TABSTOP, ID_DEL, 304, 170, 72, 28 },
    { M_LIST, L"BUTTON", L"▲", WS_TABSTOP, ID_UP, 378, 170, 23, 28 },
    { M_LIST, L"BUTTON", L"▼", WS_TABSTOP, ID_DOWN, 401, 170, 23, 28 },
    { M_LIST, L"STATIC", L"", SS_ENDELLIPSIS, ID_HINT, 20, 206, 404, 18 },

    // Listede secili yerin ayarlari; imlec modunda genel tiklama ayari
    { M_ALL, L"BUTTON", L"Tıklama", BS_GROUPBOX, ID_SPOTBOX, 8, 240, 428, 82 },
    { M_ALL, L"STATIC", L"Fare tuşu:", 0, 0, 20, 264, 78, 18 },
    { M_ALL, L"COMBOBOX", L"", COMBO | WS_GROUP, ID_BTN, 100, 260, 102, 120 },
    { M_ALL, L"STATIC", L"Tıklama türü:", 0, 0, 222, 264, 80, 18 },
    { M_ALL, L"COMBOBOX", L"", COMBO, ID_TYPE, 304, 260, 120, 120 },
    { M_LIST, L"STATIC", L"Tıklamadan önce bekle:", 0, 0, 20, 295, 138, 18 },
    { M_LIST, L"EDIT", L"", EDITN, ID_DELAY, 160, 292, 60, 22 },
    { M_LIST, L"STATIC", L"ms", 0, 0, 225, 295, 22, 18 },
    { M_LIST, L"BUTTON", L"Hepsine uygula", WS_TABSTOP, ID_ALL, 304, 290, 120, 26 },

    { M_ALL, L"BUTTON", L"Ayrıntılar", BS_GROUPBOX, 0, 8, 328, 428, 82 },
    { M_TRIG, L"STATIC", L"1'in şu kadar yakınına tıklasam da say:", 0, 0, 20, 353, 222, 18 },
    { M_TRIG, L"EDIT", L"30", EDITN | WS_GROUP, ID_RADIUS, 244, 350, 44, 22 },
    { M_TRIG, L"STATIC", L"piksel", 0, 0, 293, 353, 70, 18 },
    { M_TRIG, L"BUTTON", L"Bitince fareyi geri getir", CHECK, ID_RESTORE, 20, 381, 222, 20 },
    { M_SEQ, L"STATIC", L"Turlar arası bekleme:", 0, 0, 20, 353, 138, 18 },
    { M_CUR, L"STATIC", L"Tıklamalar arası:", 0, 0, 20, 353, 138, 18 },
    { M_TIME, L"EDIT", L"0", EDITN, ID_HOUR, 160, 350, 30, 22 },
    { M_TIME, L"STATIC", L"saat", 0, 0, 193, 353, 31, 18 },
    { M_TIME, L"EDIT", L"0", EDITN, ID_MIN, 226, 350, 30, 22 },
    { M_TIME, L"STATIC", L"dk", 0, 0, 259, 353, 30, 18 },
    { M_TIME, L"EDIT", L"0", EDITN, ID_SEC, 291, 350, 30, 22 },
    { M_TIME, L"STATIC", L"sn", 0, 0, 324, 353, 18, 18 },
    { M_TIME, L"EDIT", L"100", EDITN, ID_MS, 344, 350, 52, 22 },
    { M_TIME, L"STATIC", L"ms", 0, 0, 399, 353, 26, 18 },
    { M_TIME, L"BUTTON", L"Rastgele sapma ±", CHECK, ID_RND, 20, 381, 130, 20 },
    { M_TIME, L"EDIT", L"40", EDITN, ID_RNDMS, 160, 380, 50, 22 },
    { M_TIME, L"STATIC", L"ms", 0, 0, 215, 383, 22, 18 },
    { M_ALL, L"BUTTON", L"Oyun modu", CHECK, ID_GAME, 252, 381, 90, 20 },
    { M_ALL, L"EDIT", L"30", EDITN, ID_HOLD, 344, 380, 52, 22 },
    { M_ALL, L"STATIC", L"ms", 0, 0, 399, 383, 26, 18 },

    { M_ALL, L"BUTTON", L"Tekrar", BS_GROUPBOX, 0, 8, 416, 428, 52 },
    { M_ALL, L"BUTTON", L"Tekrarla", RADIO | WS_GROUP | WS_TABSTOP, ID_REPN, 20, 438, 76, 20 },
    { M_ALL, L"BUTTON", L"Durdurana kadar", RADIO, ID_REPINF, 244, 438, 180, 20 },
    { M_ALL, L"EDIT", L"1", EDITN | WS_GROUP, ID_REPCOUNT, 100, 437, 60, 22 },
    { M_ALL, L"STATIC", L"kez", 0, ID_REPUNIT, 166, 440, 60, 18 },

    { M_ALL, L"STATIC", L"Başlat/durdur kısayolu:", 0, 0, 12, 481, 134, 18 },
    { M_ALL, HOTKEY_CLASSW, L"", WS_TABSTOP | WS_BORDER, ID_HOTKEY, 150, 478, 130, 22 },
    { M_ALL, L"COMBOBOX", L"", COMBO, ID_LANG, 326, 477, 110, 160 },
    { M_ALL, L"BUTTON", L"Başlat", WS_TABSTOP, ID_START, 8, 509, 210, 38 },
    { M_ALL, L"BUTTON", L"Durdur", WS_TABSTOP | WS_DISABLED, ID_STOP, 226, 509, 210, 38 },
    { M_ALL, L"STATIC", L"", SS_ENDELLIPSIS | SS_NOPREFIX, ID_STATUS, 10, 555, 426, 18 },
};
#define NCTL (sizeof ctls / sizeof *ctls)

typedef struct {
    POINT p;
    int wait, btn, type;            // tiklamadan once bekleme (ms); 0 sol 1 sag 2 orta; 0 tek 1 cift
} Spot;

typedef struct { int id; wchar_t name[NAMELEN]; } Profile;   // ayar dosyasinda [profil<id>]

typedef struct {
    int mode, rnd, radius, restore, viaHotkey;
    int hold;                       // oyun modu: tus kac ms basili kalsin, 0 kapali
    LONGLONG interval, limit;
} Config;

static HWND hwnd, hctl[NCTL], mark[MAXPT];
static HFONT font, fontBold;
static BOOL active;                 // pencere onde mi
static volatile LONG skipped;       // kendi penceremizin altinda kaldigi icin atlanan tiklama var mi
static HHOOK hook;
static HANDLE evStop, semTrig, timerHi, worker;
static Config cfg;
static Spot pts[MAXPT];             // calisirken degistirilemez (dugmeler kapali)
static Spot cur;                    // imlec modunun tusu ve turu (yeri ve beklemesi kullanilmaz)
static int npts;
static Profile prof[MAXPROF];
static int nprof, curProf;
static BOOL naming, asking, filling; // profil adi yaziliyor / silme sorusu acik / kutulari program dolduruyor
static volatile LONG64 clickCount;
static LONGLONG lastUp;             // oyun modunda tusun son birakildigi an
static LONGLONG qpf;
static int picking;                 // 0, ID_ADD veya ID_CHANGE
static BOOL pickDown, armed;
static POINT pickPt;
static wchar_t iniPath[MAX_PATH + 8], keyName[64];

#define H(id) GetDlgItem(hwnd, id)
#define CHECKED(id) (IsDlgButtonChecked(hwnd, id) == BST_CHECKED)

static int lang;                    // diller.h icindeki sutun

// Turkce metnin secili dildeki karsiligi
static const wchar_t *T(const wchar_t *s) {
    for (int i = 0; lang && i < _countof(texts); i++)
        if (!wcscmp(texts[i][0], s)) return texts[i][lang];
    return s;
}

// Metni cevirip durum satirina yazar
static void status(const wchar_t *fmt, ...) {
    wchar_t b[256];
    va_list v;
    va_start(v, fmt);
    _vsnwprintf_s(b, 256, _TRUNCATE, T(fmt), v);
    va_end(v);
    SetDlgItemTextW(hwnd, ID_STATUS, b);
}

// ---------------------------------------------------------------- tiklama motoru

static LONGLONG now(void) { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }

// Hedef zamana kadar uyur (bos dongu yok). Durdurulduysa TRUE doner.
static BOOL waitUntil(LONGLONG target) {
    LONGLONG d = target - now();
    if (d <= 0) return WaitForSingleObject(evStop, 0) == WAIT_OBJECT_0;
    LARGE_INTEGER due;
    due.QuadPart = -(LONGLONG)((double)d * 1e7 / (double)qpf) - 1;
    SetWaitableTimer(timerHi, &due, 0, NULL, NULL, FALSE);
    HANDLE h[2] = { evStop, timerHi };
    return WaitForMultipleObjects(2, h, FALSE, INFINITE) == WAIT_OBJECT_0;
}
static BOOL waitMs(LONGLONG ms) { return waitUntil(now() + ms * qpf / 1000); }

static void addMove(INPUT *in, POINT p) {
    LONGLONG vx = GetSystemMetrics(SM_XVIRTUALSCREEN), vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    LONGLONG vw = GetSystemMetrics(SM_CXVIRTUALSCREEN), vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    in->type = INPUT_MOUSE;
    in->mi.dx = (LONG)(((p.x - vx) * 65536 + vw - 1) / vw);
    in->mi.dy = (LONG)(((p.y - vy) * 65536 + vh - 1) / vh);
    in->mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;
    in->mi.dwExtraInfo = MAGIC;
}

// Nokta kendi penceremizin ustunde mi? (Durdur'a, X'e ya da Baslat'a kendimiz basmayalim)
static BOOL onSelf(POINT p) { return GetAncestor(WindowFromPoint(p), GA_ROOT) == hwnd; }

static LONGLONG after(LONGLONG t, LONGLONG ms) { return t + ms * qpf / 1000; }

// Oyun modu: bazi oyunlar fareye ve tusa saniyede 30-60 kez bakar, anlik tiklamayi gormez.
// Bu yuzden fare once gider, tus cfg.hold kadar basili, iki basis arasinda da en az o kadar bos kalir.
// Ortasinda durdurulsa bile basili tus mutlaka birakilir.
static void holdClick(const INPUT *dn, const INPUT *up, int times, const POINT *to) {
    for (int i = 0; i < times; i++) {
        INPUT in[2] = { 0 };
        int n = 0;
        BOOL quit;
        if (i && waitUntil(after(lastUp, cfg.hold))) return;
        if (to) addMove(&in[n++], *to);     // bu arada fare oynadiysa yine dogru yere basilsin
        in[n++] = *dn;
        SendInput(n, in, sizeof *in);
        quit = waitMs(cfg.hold);
        SendInput(1, (INPUT *)up, sizeof *up);
        lastUp = now();
        if (quit) return;
    }
}

// move FALSE ise imlecin oldugu yere tiklar. Kendi penceremize denk geliyorsa tiklamaz, FALSE doner.
static BOOL click(const Spot *s, BOOL move) {
    static const DWORD dn[] = { MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_MIDDLEDOWN };
    static const DWORD up[] = { MOUSEEVENTF_LEFTUP, MOUSEEVENTF_RIGHTUP, MOUSEEVENTF_MIDDLEUP };
    INPUT in[5] = { 0 };
    int n = 0, b = s->btn;
    POINT at = s->p;
    if (cfg.hold && !(move && onSelf(at))) {
        LONGLONG t = after(lastUp, cfg.hold);
        if (move) {
            addMove(&in[0], at);
            SendInput(1, in, sizeof *in);
            ZeroMemory(in, sizeof in);
            t = max(t, after(now(), cfg.hold));
        }
        if (waitUntil(t)) return FALSE;
    }
    if (!move) GetCursorPos(&at);
    if (onSelf(at)) { skipped = 1; return FALSE; }
    if (b < 2 && GetSystemMetrics(SM_SWAPBUTTON)) b = 1 - b;
    if (cfg.hold) {
        INPUT d = { 0 }, u = { 0 };
        d.type = u.type = INPUT_MOUSE;
        d.mi.dwFlags = dn[b]; u.mi.dwFlags = up[b];
        d.mi.dwExtraInfo = u.mi.dwExtraInfo = MAGIC;
        holdClick(&d, &u, s->type + 1, move ? &at : NULL);
        InterlockedIncrement64(&clickCount);
        return TRUE;
    }
    if (move) addMove(&in[n++], at);
    for (int i = 0; i <= s->type; i++) {
        in[n].type = INPUT_MOUSE; in[n].mi.dwFlags = dn[b]; in[n++].mi.dwExtraInfo = MAGIC;
        in[n].type = INPUT_MOUSE; in[n].mi.dwFlags = up[b]; in[n++].mi.dwExtraInfo = MAGIC;
    }
    SendInput(n, in, sizeof *in);
    InterlockedIncrement64(&clickCount);
    return TRUE;
}

static LONGLONG nextInterval(void) {
    static unsigned s = 0;
    LONGLONG iv = cfg.interval;
    if (cfg.rnd > 0) {
        if (!s) s = (unsigned)now() | 1;
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        iv += (LONGLONG)(s % (2u * cfg.rnd + 1)) - cfg.rnd;
    }
    return iv < 1 ? 1 : iv;
}

static DWORD WINAPI run(LPVOID unused) {
    LONG64 done = 0;
    (void)unused;
    // Kisayolla baslatildiysa Alt/Ctrl/Shift birakilsin, yoksa Alt+tik olur
    for (int i = 0; cfg.viaHotkey && i < 100; i++) {
        if (GetAsyncKeyState(VK_MENU) >= 0 && GetAsyncKeyState(VK_CONTROL) >= 0 && GetAsyncKeyState(VK_SHIFT) >= 0) break;
        if (waitMs(10)) goto end;
    }
    if (cfg.mode == MODE_TRIGGER) {
        HANDLE h[2] = { evStop, semTrig };
        while (WaitForMultipleObjects(2, h, FALSE, INFINITE) == WAIT_OBJECT_0 + 1) {
            POINT old = { 0 };
            BOOL quit = FALSE, moved = FALSE;
            int vk = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;
            for (int i = 1; i < npts && !quit; i++) {
                if ((quit = waitMs(max(1, pts[i].wait))) != FALSE) break;
                // Kullanici tusu yine basili tutuyorsa birakmasini bekle, tiklamasini bozma
                while (GetAsyncKeyState(vk) < 0 && !(quit = waitMs(5))) {}
                if (quit) break;
                if (i == 1) GetCursorPos(&old);
                if (click(&pts[i], TRUE) || cfg.hold) moved = TRUE;
            }
            if (cfg.restore && moved) {
                INPUT back = { 0 };
                if (waitMs(15)) quit = TRUE;    // hedef program tiklamayi islesin
                addMove(&back, old);
                SendInput(1, &back, sizeof back);
            }
            if (quit) break;
            if (cfg.limit && ++done >= cfg.limit) break;
        }
    } else {
        LONGLONG next = now();
        for (;;) {
            if (cfg.mode == MODE_SEQ) {
                BOOL quit = FALSE;
                for (int i = 0; i < npts; i++) {
                    if (i) {
                        next += max(1, pts[i].wait) * qpf / 1000;
                        if (cfg.hold && now() - next > qpf / 20) next = now();  // basili tutma suresi sonraki beklemeyi yemesin
                        if ((quit = waitUntil(next)) != FALSE) break;
                    }
                    click(&pts[i], TRUE);
                }
                if (quit) break;
                done++;
            } else if (click(&cur, FALSE)) {
                done++;
            }
            if (cfg.limit && done >= cfg.limit) break;
            next += nextInterval() * qpf / 1000;
            if (now() - next > qpf / 20) next = now();  // geride kaldiysa patlama yapma
            if (waitUntil(next)) break;
        }
    }
end:
    PostMessageW(hwnd, WM_DONE, 0, 0);
    return 0;
}

// ---------------------------------------------------------------- fare kancasi
// Sadece konum secerken ya da "ben 1'e tiklayinca" modu calisirken takilidir.

static BOOL nearFirst(POINT p) {
    return abs(p.x - pts[0].p.x) <= cfg.radius && abs(p.y - pts[0].p.y) <= cfg.radius && !onSelf(p);
}

static LRESULT CALLBACK mouseHook(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION && (w == WM_LBUTTONDOWN || w == WM_LBUTTONUP)) {
        const MSLLHOOKSTRUCT *m = (const MSLLHOOKSTRUCT *)l;
        if (m->dwExtraInfo != MAGIC) {
            if (picking) {
                if (w == WM_LBUTTONDOWN) { pickDown = TRUE; pickPt = m->pt; return 1; }
                if (pickDown) {
                    pickDown = FALSE;
                    PostMessageW(hwnd, WM_PICKED, (WPARAM)pickPt.x, (LPARAM)pickPt.y);
                    return 1;
                }
            } else if (w == WM_LBUTTONDOWN) {
                armed = nearFirst(m->pt);
            } else {
                if (armed && nearFirst(m->pt)) PostMessageW(hwnd, WM_TRIG, 0, 0);
                armed = FALSE;
            }
        }
    }
    return CallNextHookEx(NULL, code, w, l);
}

static BOOL setHook(BOOL on) {
    if (on && !hook) hook = SetWindowsHookExW(WH_MOUSE_LL, mouseHook, GetModuleHandleW(NULL), 0);
    if (!on && hook) { UnhookWindowsHookEx(hook); hook = NULL; }
    return !on || hook;
}

// ---------------------------------------------------------------- arayuz

static int mode(void) { return CHECKED(ID_MCUR) ? MODE_CURSOR : CHECKED(ID_MTRIG) ? MODE_TRIGGER : MODE_SEQ; }

static int selected(void) { return (int)SendDlgItemMessageW(hwnd, ID_LIST, LB_GETCURSEL, 0, 0); }

// "2.  788, 478  500 ms  Sol x2"
static void rowText(int i, wchar_t *b, int n) {
    static const wchar_t *const btns[] = { L"Sol", L"Sağ", L"Orta" };
    const Spot *s = &pts[i];
    wchar_t wait[24] = L"";
    if (i) swprintf_s(wait, 24, L"%d ms", s->wait);
    if (!i && mode() == MODE_TRIGGER) _snwprintf_s(b, n, _TRUNCATE, L" 1.\t%d, %d\t\t%s", s->p.x, s->p.y, T(L"Sen"));
    else _snwprintf_s(b, n, _TRUNCATE, L" %d.\t%d, %d\t%s\t%s%s", i + 1, s->p.x, s->p.y, wait, T(btns[s->btn]), s->type ? L" ×2" : L"");
}

static void fillList(int sel) {
    wchar_t b[96];
    SendDlgItemMessageW(hwnd, ID_LIST, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < npts; i++) {
        rowText(i, b, 96);
        SendDlgItemMessageW(hwnd, ID_LIST, LB_ADDSTRING, 0, (LPARAM)b);
    }
    SendDlgItemMessageW(hwnd, ID_LIST, LB_SETCURSEL, (WPARAM)sel, 0);
}

// Sadece secili satiri yeniler (yazarken liste ziplamasin)
static void refreshRow(int i) {
    wchar_t b[96];
    int top = (int)SendDlgItemMessageW(hwnd, ID_LIST, LB_GETTOPINDEX, 0, 0);
    rowText(i, b, 96);
    SendDlgItemMessageW(hwnd, ID_LIST, WM_SETREDRAW, FALSE, 0);
    SendDlgItemMessageW(hwnd, ID_LIST, LB_DELETESTRING, i, 0);
    SendDlgItemMessageW(hwnd, ID_LIST, LB_INSERTSTRING, i, (LPARAM)b);
    SendDlgItemMessageW(hwnd, ID_LIST, LB_SETCURSEL, i, 0);
    SendDlgItemMessageW(hwnd, ID_LIST, LB_SETTOPINDEX, top, 0);
    SendDlgItemMessageW(hwnd, ID_LIST, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(H(ID_LIST), NULL, TRUE);
}

// Tiklama kutusu su an neyi ayarliyor? NULL: hicbir seyi (secim yok ya da 1'e kullanici tikliyor)
static Spot *target(void) {
    int s = selected();
    if (mode() == MODE_CURSOR) return &cur;
    return s < 0 || (!s && mode() == MODE_TRIGGER) ? NULL : &pts[s];
}

// Tiklama kutusunu secili yere gore doldurur
static void showSpot(BOOL idle) {
    const Spot *t = target();
    int s = selected();
    BOOL list = mode() != MODE_CURSOR, wait = list && t && s > 0;
    wchar_t b[96], old[96];
    filling = TRUE;
    SendDlgItemMessageW(hwnd, ID_BTN, CB_SETCURSEL, (WPARAM)(t ? t->btn : -1), 0);
    SendDlgItemMessageW(hwnd, ID_TYPE, CB_SETCURSEL, (WPARAM)(t ? t->type : -1), 0);
    if (wait) SetDlgItemInt(hwnd, ID_DELAY, t->wait, FALSE);
    else SetDlgItemTextW(hwnd, ID_DELAY, L"");
    filling = FALSE;
    EnableWindow(H(ID_BTN), idle && t);
    EnableWindow(H(ID_TYPE), idle && t);
    EnableWindow(H(ID_DELAY), idle && wait);
    EnableWindow(H(ID_ALL), idle && t && list && npts > 1);
    if (!list || s < 0) wcscpy_s(b, 96, T(L"Tıklama"));
    else swprintf_s(b, 96, T(t ? L"%d. yerin ayarı" : L"%d. yer: buna sen tıklıyorsun"), s + 1);
    GetDlgItemTextW(hwnd, ID_SPOTBOX, old, 96);
    if (wcscmp(b, old)) {
        RECT r;
        GetWindowRect(H(ID_SPOTBOX), &r);
        MapWindowPoints(NULL, hwnd, (POINT *)&r, 2);
        r.bottom = r.top + (r.bottom - r.top) / 4;
        SetDlgItemTextW(hwnd, ID_SPOTBOX, b);
        InvalidateRect(hwnd, &r, TRUE);     // eski basligin izi kalmasin
    }
}

// ---- ekrandaki numaralar: her yer icin kucuk, tiklamayi alttaki pencereye geciren bir pencere

static LRESULT CALLBACK markProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        RECT r;
        wchar_t t[8];
        int i = (int)GetWindowLongPtrW(w, GWLP_USERDATA);
        HDC dc = BeginPaint(w, &ps);
        HBRUSH br = CreateSolidBrush(i == 1 && mode() == MODE_TRIGGER ? RGB(16, 124, 65) : RGB(0, 95, 184));
        GetClientRect(w, &r);
        FillRect(dc, &r, br);
        DeleteObject(br);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        SelectObject(dc, fontBold);
        swprintf_s(t, 8, L"%d", i);
        DrawTextW(dc, t, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        EndPaint(w, &ps);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

// Sadece pencere ondeyken, calismiyorken ve liste kullaniliyorken gorunurler.
static void updateMarks(void) {
    BOOL on = active && !worker && !IsIconic(hwnd) && mode() != MODE_CURSOR;
    int s = MulDiv(26, GetDpiForWindow(hwnd), 96);
    RECT own;
    GetWindowRect(hwnd, &own);
    for (int i = 0; i < MAXPT; i++) {
        if (!on || i >= npts || PtInRect(&own, pts[i].p)) {
            if (mark[i]) ShowWindow(mark[i], SW_HIDE);
            continue;
        }
        if (!mark[i]) {
            mark[i] = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST,
                                      APPID L"Isaret", L"", WS_POPUP, 0, 0, 0, 0, hwnd, NULL, GetModuleHandleW(NULL), NULL);
            if (!mark[i]) return;
            SetWindowLongPtrW(mark[i], GWLP_USERDATA, i + 1);
            SetLayeredWindowAttributes(mark[i], 0, 225, LWA_ALPHA);
        }
        SetWindowRgn(mark[i], CreateEllipticRgn(0, 0, s + 1, s + 1), FALSE);
        SetWindowPos(mark[i], HWND_TOPMOST, pts[i].p.x - s / 2, pts[i].p.y - s / 2, s, s, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        InvalidateRect(mark[i], NULL, FALSE);
    }
}

static void updateHint(void) {
    const wchar_t *t;
    if (mode() == MODE_TRIGGER)
        t = npts == 0 ? L"En az 2 yer ekle: 1'e sen tıklayacaksın, 2'ye program."
          : npts == 1 ? L"1 yer daha ekle: ona program tıklayacak."
          : npts == 2 ? L"Başlat, sonra 1'e tıkla. Program 2'ye tıklar."
          : npts == 3 ? L"Başlat, sonra 1'e tıkla. Program sırayla 2 ve 3'e tıklar."
                      : L"Başlat, sonra 1'e tıkla. Program sırayla 2, 3, 4… tıklar.";
    else
        t = npts == 0 ? L"\"Yer ekle\"ye bas, sonra ekranda tıklanacak yere tıkla."
          : npts == 1 ? L"Başlatınca program hep 1'e tıklar."
          : npts == 2 ? L"Başlatınca program 1, 2, 1, 2… diye tıklar."
                      : L"Başlatınca program 1, 2, 3… diye tıklar, sonra başa döner.";
    SetDlgItemTextW(hwnd, ID_HINT, T(t));
    SetDlgItemTextW(hwnd, ID_REPUNIT, T(mode() == MODE_CURSOR ? L"kez" : L"tur"));
}

static void updateEnabled(void) {
    BOOL idle = !worker && !picking;
    for (int id = ID_HOUR; id <= ID_START; id++) EnableWindow(H(id), idle);
    EnableWindow(H(ID_RNDMS), idle && CHECKED(ID_RND));
    EnableWindow(H(ID_REPCOUNT), idle && CHECKED(ID_REPN));
    EnableWindow(H(ID_ADD), idle && npts < MAXPT);
    EnableWindow(H(ID_CHANGE), idle && selected() >= 0);
    EnableWindow(H(ID_DEL), idle && selected() >= 0);
    EnableWindow(H(ID_LANG), idle);
    EnableWindow(H(ID_PROF), idle);
    EnableWindow(H(ID_PNEW), idle && nprof < MAXPROF);
    EnableWindow(H(ID_PREN), idle);
    EnableWindow(H(ID_PDEL), idle && nprof > 1);
    EnableWindow(H(ID_GAME), idle);
    EnableWindow(H(ID_HOLD), idle && CHECKED(ID_GAME));
    EnableWindow(H(ID_UP), idle && selected() > 0);
    EnableWindow(H(ID_DOWN), idle && selected() >= 0 && selected() < npts - 1);
    showSpot(idle);
    EnableWindow(H(ID_STOP), worker != NULL);
    updateHint();
    updateMarks();
}
static void ready(void) {
    if (*keyName) status(L"Hazır. Başlatmak ve durdurmak için %s.", keyName);
    else status(L"Hazır. Kısayol tuşu ayarlı değil.");
}


static BOOL save(void);
static void endName(BOOL keep);

static int readNum(int id, int max) {
    BOOL ok;
    UINT v = GetDlgItemInt(hwnd, id, &ok, FALSE);
    return !ok ? 0 : v > (UINT)max ? max : (int)v;
}

static void start(BOOL viaHotkey) {
    if (worker || picking || asking) return;
    endName(TRUE);
    cfg.mode = mode();
    cfg.viaHotkey = viaHotkey;
    cfg.interval = readNum(ID_HOUR, 9999) * 3600000LL + readNum(ID_MIN, 99999) * 60000LL
                 + readNum(ID_SEC, 999999) * 1000LL + readNum(ID_MS, 99999999);
    cfg.rnd = CHECKED(ID_RND) ? readNum(ID_RNDMS, 1000000) : 0;
    cfg.limit = CHECKED(ID_REPN) ? max(1, readNum(ID_REPCOUNT, 2000000000)) : 0;
    cfg.radius = readNum(ID_RADIUS, 10000);
    cfg.hold = CHECKED(ID_GAME) ? max(1, readNum(ID_HOLD, 1000)) : 0;
    cfg.restore = CHECKED(ID_RESTORE);
    if (cfg.mode == MODE_SEQ && npts < 1) { status(L"Önce \"Yer ekle\" ile en az 1 yer ekle."); return; }
    if (cfg.mode == MODE_TRIGGER && npts < 2) { status(L"Önce \"Yer ekle\" ile en az 2 yer ekle."); return; }
    for (int i = 0; cfg.mode != MODE_CURSOR && i < npts; i++)
        if (!MonitorFromPoint(pts[i].p, MONITOR_DEFAULTTONULL)) { status(L"%d. yer artık ekranda değil, yerini değiştir.", i + 1); return; }
    // Kisayol yoksa fareyi surekli kullanan modlari durdurmak cok zor olur
    if (cfg.mode != MODE_TRIGGER && !*keyName) { status(L"Önce çalışan bir kısayol seç, yoksa durduramazsın."); return; }
    save();
    armed = FALSE;
    skipped = 0;
    clickCount = 0;
    lastUp = 0;
    ResetEvent(evStop);
    while (WaitForSingleObject(semTrig, 0) == WAIT_OBJECT_0) {}
    if (cfg.mode == MODE_TRIGGER && !setHook(TRUE)) { status(L"Fare dinlenemedi (hata %lu).", GetLastError()); return; }
    worker = CreateThread(NULL, 0, run, NULL, 0, NULL);
    if (!worker) { setHook(FALSE); status(L"Başlatılamadı (hata %lu).", GetLastError()); return; }
    SetThreadPriority(worker, THREAD_PRIORITY_ABOVE_NORMAL);
    SetTimer(hwnd, 1, 250, NULL);
    updateEnabled();
    status(cfg.mode == MODE_TRIGGER ? L"Çalışıyor: 1'e tıklamanı bekliyorum…"
         : cfg.mode == MODE_CURSOR ? L"Çalışıyor: fareyi tıklanacak yere götür." : L"Çalışıyor…");
}

static void stop(void) { if (worker) SetEvent(evStop); }

static void endPick(void) {
    picking = 0;
    pickDown = FALSE;
    setHook(FALSE);
    UnregisterHotKey(hwnd, HK_ESC);
    updateEnabled();
}

static void beginPick(int id) {
    if (!setHook(TRUE)) { status(L"Fare dinlenemedi (hata %lu).", GetLastError()); return; }
    picking = id;
    pickDown = FALSE;
    RegisterHotKey(hwnd, HK_ESC, MOD_NOREPEAT, VK_ESCAPE);
    updateEnabled();
    status(L"%d. yer için ekranda istediğin yere tıkla.  (Esc: vazgeç)", id == ID_ADD ? npts + 1 : selected() + 1);
}

static void applyHotkey(void) {
    WORD hk = (WORD)SendDlgItemMessageW(hwnd, ID_HOTKEY, HKM_GETHOTKEY, 0, 0);
    UINT vk = LOBYTE(hk), f = HIBYTE(hk), mod = MOD_NOREPEAT;
    wchar_t k[32] = L"", t[96];
    UnregisterHotKey(hwnd, HK_TOGGLE);
    *keyName = 0;
    if (f & HOTKEYF_CONTROL) mod |= MOD_CONTROL;
    if (f & HOTKEYF_ALT) mod |= MOD_ALT;
    if (f & HOTKEYF_SHIFT) mod |= MOD_SHIFT;
    if (vk) {
        BOOL typing = !(mod & (MOD_CONTROL | MOD_ALT)) && !(vk >= VK_F1 && vk <= VK_F24);
        GetKeyNameTextW((LONG)(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC) << 16) | ((f & HOTKEYF_EXT) ? 1 << 24 : 0), k, 32);
        if (typing) status(L"Tek harf olmaz: F tuşu ya da Ctrl/Alt ile bir tuş seç.");
        else if (!RegisterHotKey(hwnd, HK_TOGGLE, mod, vk)) status(L"Bu kısayolu başka bir program kullanıyor, başka bir tuş seç.");
        else swprintf_s(keyName, 64, L"%s%s%s%s", (mod & MOD_CONTROL) ? L"CTRL+" : L"",
                        (mod & MOD_ALT) ? L"ALT+" : L"", (mod & MOD_SHIFT) ? L"SHIFT+" : L"", k);
    }
    if (*keyName || !vk) ready();
    swprintf_s(t, 96, T(*keyName ? L"Başlat (%s)" : L"Başlat"), keyName);
    SetDlgItemTextW(hwnd, ID_START, t);
    swprintf_s(t, 96, T(*keyName ? L"Durdur (%s)" : L"Durdur"), keyName);
    SetDlgItemTextW(hwnd, ID_STOP, t);
}

// ---------------------------------------------------------------- ayar dosyasi

// Kayitli dil yoksa Windows'un dili, o da listede yoksa Ingilizce
static int defaultLang(void) {
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_TURKISH: return 0;
    case LANG_GERMAN:  return 2;
    case LANG_SPANISH: return 3;
    case LANG_FRENCH:  return 4;
    default:           return 1;
    }
}

// [ayar]: dil, kisayol ve profil listesi. [profil<id>]: geri kalan her sey, her profil icin ayri.
// Eski surumde hepsi [ayar] icindeydi; o dosya ilk profil olarak okunur ve ilk kayitta yenisine cevrilir.
static const int editIds[] = { ID_HOUR, ID_MIN, ID_SEC, ID_MS, ID_RNDMS, ID_REPCOUNT, ID_RADIUS, ID_HOLD };
static const wchar_t *const editKeys[] = { L"saat", L"dk", L"sn", L"ms", L"sapma_ms", L"tekrar", L"alan", L"basili" };
static const wchar_t *const editDefs[] = { L"0", L"0", L"0", L"100", L"40", L"1", L"30", L"30" };

// Bolumler bellekte toplanip tek seferde yazilir (satir satir yazmak diski yavaslatiyor)
static wchar_t iniBuf[12288], lastGlobal[12288], lastProf[12288];
static int iniLen;
static BOOL iniNew;                 // dosya yeni duzende mi

static void putStr(const wchar_t *k, const wchar_t *v) {
    int n = _snwprintf_s(iniBuf + iniLen, _countof(iniBuf) - iniLen - 1, _TRUNCATE, L"%s=%s", k, v);
    if (n > 0) iniLen += n + 1;
}
static void putInt(const wchar_t *k, int v) {
    wchar_t b[16];
    swprintf_s(b, 16, L"%d", v);
    putStr(k, b);
}

static void readSec(const wchar_t *sec) {
    if (!GetPrivateProfileSectionW(sec, iniBuf, _countof(iniBuf), iniPath)) iniBuf[0] = iniBuf[1] = 0;
}
static const wchar_t *getStr(const wchar_t *k, const wchar_t *def) {
    size_t n = wcslen(k);
    for (const wchar_t *p = iniBuf; *p; p += wcslen(p) + 1)
        if (!_wcsnicmp(p, k, n) && p[n] == L'=') return p + n + 1;
    return def;
}
static int getInt(const wchar_t *k, int def) {
    const wchar_t *v = getStr(k, L"");
    return *v ? _wtoi(v) : def;
}
static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void secName(wchar_t *b, int id) { swprintf_s(b, 32, L"profil%d", id); }

// iniBuf'taki bolumu yazar. Degisiklik yoksa diske dokunmaz.
static BOOL flush(const wchar_t *sec, wchar_t *last) {
    iniBuf[iniLen] = 0;
    if (!memcmp(iniBuf, last, (iniLen + 1) * sizeof *iniBuf)) return TRUE;
    if (!WritePrivateProfileSectionW(sec, iniBuf, iniPath)) return FALSE;
    memcpy(last, iniBuf, (iniLen + 1) * sizeof *iniBuf);
    return TRUE;
}

// Bos ve UTF-16 bir dosya acar, yoksa Windows profil adlarindaki bazi harfleri kaybeder.
// Eski duzendeki dosya silinmez, sonuna .eski eklenir.
static void newFile(void) {
    wchar_t bak[_countof(iniPath) + 8];
    DWORD n;
    swprintf_s(bak, _countof(bak), L"%s.eski", iniPath);
    MoveFileExW(iniPath, bak, MOVEFILE_REPLACE_EXISTING);
    HANDLE f = CreateFileW(iniPath, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f != INVALID_HANDLE_VALUE) { WriteFile(f, L"\xFEFF", 2, &n, NULL); CloseHandle(f); }
    *lastGlobal = *lastProf = 0;
    iniNew = TRUE;
}

static BOOL save(void) {
    wchar_t b[64], sec[32];
    if (!iniNew || GetFileAttributesW(iniPath) == INVALID_FILE_ATTRIBUTES) newFile();
    iniLen = 0;
    for (int i = 0; i < _countof(editIds); i++) {
        GetDlgItemTextW(hwnd, editIds[i], b, 32);
        putStr(editKeys[i], b);
    }
    putInt(L"sapma", CHECKED(ID_RND));
    putInt(L"oyun", CHECKED(ID_GAME));
    putInt(L"tus", cur.btn);
    putInt(L"tur", cur.type);
    putInt(L"sinirli", CHECKED(ID_REPN));
    putInt(L"mod", mode());
    putInt(L"ben_tikla", CHECKED(ID_MTRIG));
    putInt(L"geri_getir", CHECKED(ID_RESTORE));
    putInt(L"konum_sayisi", npts);
    for (int i = 0; i < npts; i++) {        // yer = x,y,bekleme,tus,tur
        wchar_t k[16];
        swprintf_s(k, 16, L"yer%d", i + 1);
        swprintf_s(b, 64, L"%d,%d,%d,%d,%d", pts[i].p.x, pts[i].p.y, pts[i].wait, pts[i].btn, pts[i].type);
        putStr(k, b);
    }
    secName(sec, prof[curProf].id);
    if (!flush(sec, lastProf)) return FALSE;

    wchar_t ids[MAXPROF * 5] = L"";
    iniLen = 0;
    putInt(L"dil", lang);
    putInt(L"kisayol", (int)SendDlgItemMessageW(hwnd, ID_HOTKEY, HKM_GETHOTKEY, 0, 0));
    putInt(L"secili", curProf);
    for (int i = 0; i < nprof; i++) {
        swprintf_s(b, 64, i ? L",%d" : L"%d", prof[i].id);
        wcscat_s(ids, _countof(ids), b);
        swprintf_s(b, 64, L"ad%d", prof[i].id);
        putStr(b, prof[i].name);
    }
    putStr(L"profiller", ids);
    return flush(L"ayar", lastGlobal);
}

// Dil, kisayol ve profil adlari
static void loadGlobal(void) {
    const wchar_t *v;
    wchar_t k[16], *e;
    readSec(L"ayar");
    lang = getInt(L"dil", defaultLang());
    if (lang < 0 || lang >= LANGS) lang = 1;
    SendDlgItemMessageW(hwnd, ID_HOTKEY, HKM_SETHOTKEY, getInt(L"kisayol", MAKEWORD('D', HOTKEYF_ALT)), 0);
    v = getStr(L"profiller", NULL);
    iniNew = v != NULL;
    while (v && nprof < MAXPROF) {
        int id = (int)wcstol(v, &e, 10), dup = 0;
        if (e == v) break;
        v = *e == L',' ? e + 1 : e;
        for (int i = 0; i < nprof; i++) dup |= prof[i].id == id;
        if (dup || id < 1 || id > 999) continue;
        swprintf_s(k, 16, L"ad%d", id);
        prof[nprof].id = id;
        wcsncpy_s(prof[nprof++].name, NAMELEN, getStr(k, L"?"), _TRUNCATE);
    }
    if (!nprof) {
        prof[nprof++].id = 1;
        swprintf_s(prof[0].name, NAMELEN, T(L"Profil %d"), 1);
    }
    curProf = clamp(getInt(L"secili", 0), 0, nprof - 1);
}

// Secili profili dosyadan okuyup ekrana koyar
static void loadProfile(void) {
    wchar_t b[32] = L"ayar";
    int m;
    if (iniNew) secName(b, prof[curProf].id);
    readSec(b);
    *lastProf = 0;
    m = getInt(L"mod", MODE_TRIGGER);
    cur.btn = clamp(getInt(L"tus", 0), 0, 2);
    cur.type = clamp(getInt(L"tur", 0), 0, 1);
    for (int i = 0; i < _countof(editIds); i++) SetDlgItemTextW(hwnd, editIds[i], getStr(editKeys[i], editDefs[i]));
    npts = clamp(getInt(L"konum_sayisi", 0), 0, MAXPT);
    for (int i = 0; i < npts; i++) {
        Spot *s = &pts[i];
        // Eski duzen: x1, y1 ve butun yerler icin ortak bekleme, tus, tur
        swprintf_s(b, 32, L"x%d", i + 1); s->p.x = getInt(b, 0);
        swprintf_s(b, 32, L"y%d", i + 1); s->p.y = getInt(b, 0);
        s->wait = getInt(L"bekleme", 50);
        s->btn = cur.btn;
        s->type = cur.type;
        swprintf_s(b, 32, L"yer%d", i + 1);
        swscanf_s(getStr(b, L""), L"%ld,%ld,%d,%d,%d", &s->p.x, &s->p.y, &s->wait, &s->btn, &s->type);
        s->wait = clamp(s->wait, 0, MAXWAIT);
        s->btn = clamp(s->btn, 0, 2);
        s->type = clamp(s->type, 0, 1);
    }
    CheckDlgButton(hwnd, ID_RND, getInt(L"sapma", 0) != 0);
    CheckDlgButton(hwnd, ID_GAME, getInt(L"oyun", 0) != 0);
    CheckDlgButton(hwnd, ID_RESTORE, getInt(L"geri_getir", 1) != 0);
    CheckRadioButton(hwnd, ID_REPN, ID_REPINF, getInt(L"sinirli", 0) ? ID_REPN : ID_REPINF);
    CheckRadioButton(hwnd, ID_MCUR, ID_MLIST, m == MODE_CURSOR ? ID_MCUR : ID_MLIST);
    // Eski ayar dosyasinda ben_tikla yok: mod degerinden cikar
    CheckDlgButton(hwnd, ID_MTRIG, m == MODE_CURSOR ? getInt(L"ben_tikla", 1) != 0 : m != MODE_SEQ);
    fillList(m == MODE_TRIGGER && npts > 1 ? 1 : 0);
}

// ---------------------------------------------------------------- pencere

// Kontrolleri yerlestirir, secili calisma seklinde ise yaramayanlari gizler.
static void place(void) {
    int m = mode(), dpi = (int)GetDpiForWindow(hwnd);
    BOOL vis = IsWindowVisible(hwnd);
    endName(TRUE);
    if (vis) SendMessageW(hwnd, WM_SETREDRAW, FALSE, 0);
    for (int i = 0; i < NCTL; i++) {
        const Ctl *c = &ctls[i];
        SetWindowPos(hctl[i], NULL, MulDiv(c->x, dpi, 96), MulDiv(c->y, dpi, 96), MulDiv(c->w, dpi, 96), MulDiv(c->h, dpi, 96),
                     SWP_NOZORDER | SWP_NOACTIVATE | (c->show >> m & 1 ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
    }
    if (vis) {
        SendMessageW(hwnd, WM_SETREDRAW, TRUE, 0);
        RedrawWindow(hwnd, NULL, NULL, RDW_ERASE | RDW_FRAME | RDW_INVALIDATE | RDW_ALLCHILDREN);
    }
}

static void layout(UINT dpi) {
    static const int tabs[] = { 16, 62, 106 };
    NONCLIENTMETRICSW ncm = { sizeof ncm };
    HFONT old = font, oldBold = fontBold;
    SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0, dpi);
    font = CreateFontIndirectW(&ncm.lfMessageFont);
    ncm.lfMessageFont.lfWeight = FW_SEMIBOLD;
    fontBold = CreateFontIndirectW(&ncm.lfMessageFont);
    for (int i = 0; i < NCTL; i++)
        SendMessageW(hctl[i], WM_SETFONT, (WPARAM)((ctls[i].style & BS_TYPEMASK) == BS_GROUPBOX && ctls[i].cls[0] == L'B' ? fontBold : font), FALSE);
    SendDlgItemMessageW(hwnd, ID_LIST, LB_SETTABSTOPS, _countof(tabs), (LPARAM)tabs);
    place();
    if (old) DeleteObject(old);
    if (oldBold) DeleteObject(oldBold);
}

static void modeChanged(void) {
    fillList(selected());
    place();
    updateEnabled();
}

static void listChanged(int sel) {
    fillList(sel);
    updateEnabled();
}

static void fillCombo(int id, const wchar_t *const *items, int n) {
    int sel = (int)SendDlgItemMessageW(hwnd, id, CB_GETCURSEL, 0, 0);
    SendDlgItemMessageW(hwnd, id, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < n; i++) SendDlgItemMessageW(hwnd, id, CB_ADDSTRING, 0, (LPARAM)T(items[i]));
    SendDlgItemMessageW(hwnd, id, CB_SETCURSEL, (WPARAM)sel, 0);
}

// Sabit yazilari ve acilir listeleri secili dile cevirir
static void setTexts(void) {
    static const wchar_t *const btns[] = { L"Sol", L"Sağ", L"Orta" }, *const types[] = { L"Tek", L"Çift" };
    for (int i = 0; i < NCTL; i++)
        if (*ctls[i].text && (ctls[i].cls[0] == L'B' || ctls[i].cls[0] == L'S')) SetWindowTextW(hctl[i], T(ctls[i].text));
    fillCombo(ID_BTN, btns, 3);
    fillCombo(ID_TYPE, types, 2);
}

// ---------------------------------------------------------------- profiller

static void showProfiles(void) {
    SendDlgItemMessageW(hwnd, ID_PROF, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < nprof; i++) SendDlgItemMessageW(hwnd, ID_PROF, CB_ADDSTRING, 0, (LPARAM)prof[i].name);
    SendDlgItemMessageW(hwnd, ID_PROF, CB_SETCURSEL, curProf, 0);
}

// Ad kutusu, acilir listenin yerinde gorunur. Enter ya da baska yere tiklamak kaydeder, Esc vazgecer.
static void beginName(void) {
    naming = TRUE;
    SetDlgItemTextW(hwnd, ID_PNAME, prof[curProf].name);
    ShowWindow(H(ID_PROF), SW_HIDE);
    ShowWindow(H(ID_PNAME), SW_SHOW);
    SetFocus(H(ID_PNAME));
    SendDlgItemMessageW(hwnd, ID_PNAME, EM_SETSEL, 0, -1);
}

static void endName(BOOL keep) {
    wchar_t b[NAMELEN], *p = b;
    if (!naming) return;
    naming = FALSE;                 // odak degisince buraya yeniden girilir
    GetDlgItemTextW(hwnd, ID_PNAME, b, NAMELEN);
    if (GetFocus() == H(ID_PNAME)) SetFocus(hwnd);
    ShowWindow(H(ID_PNAME), SW_HIDE);
    ShowWindow(H(ID_PROF), SW_SHOW);
    while (iswspace(*p)) p++;
    for (size_t n = wcslen(p); n && iswspace(p[n - 1]);) p[--n] = 0;
    if (!keep || !*p) { ready(); return; }
    wcscpy_s(prof[curProf].name, NAMELEN, p);
    showProfiles();
    status(save() ? L"Profil: %s" : L"Ayarlar kaydedilemedi.", prof[curProf].name);
}

static void profileChanged(void) {
    showProfiles();
    place();
    updateEnabled();
}

// Once acik olani kaydeder; kaydedemezse gecmez, yoksa o liste kaybolur
static void switchProfile(int i) {
    if (i < 0 || i == curProf) return;
    if (!save()) { showProfiles(); status(L"Ayarlar kaydedilemedi, profil değişmedi."); return; }
    curProf = i;
    loadProfile();
    profileChanged();
    status(save() ? L"Profil: %s" : L"Ayarlar kaydedilemedi.", prof[curProf].name);
}

static void newProfile(void) {
    int id = 1;
    if (nprof >= MAXPROF) return;
    if (!save()) { status(L"Ayarlar kaydedilemedi, profil değişmedi."); return; }
    for (int i = 0; i < nprof; i++) if (prof[i].id == id) { id++; i = -1; }
    curProf = nprof++;
    prof[curProf].id = id;
    swprintf_s(prof[curProf].name, NAMELEN, T(L"Profil %d"), id);
    npts = 0;                       // liste bos baslar, diger ayarlar acik profilden gelir
    fillList(-1);
    *lastProf = 0;
    profileChanged();
    status(save() ? L"Yeni profil açıldı. Adını yazıp Enter'a bas." : L"Ayarlar kaydedilemedi.");
    beginName();
}

static void deleteProfile(void) {
    wchar_t b[256], sec[32];
    int r;
    if (nprof < 2) return;
    swprintf_s(b, 256, T(L"\"%s\" profili silinsin mi?\nİçindeki yer sayısı: %d. Geri alınamaz."), prof[curProf].name, npts);
    asking = TRUE;                  // soru acikken kisayol baslatmasin
    r = MessageBoxW(hwnd, b, L"Çift Clicker", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
    asking = FALSE;
    if (r != IDYES) return;
    secName(sec, prof[curProf].id);
    nprof--;
    memmove(&prof[curProf], &prof[curProf + 1], (nprof - curProf) * sizeof *prof);
    curProf = min(curProf, nprof - 1);
    loadProfile();
    profileChanged();
    if (save()) { WritePrivateProfileStringW(sec, NULL, NULL, iniPath); status(L"Profil silindi. Açık olan: %s", prof[curProf].name); }
    else status(L"Ayarlar kaydedilemedi.");
}

// Tiklama kutusundaki degisikligi secili yere yazar
static void storeSpot(void) {
    Spot *t = target();
    if (filling || !t) return;
    t->btn = clamp((int)SendDlgItemMessageW(hwnd, ID_BTN, CB_GETCURSEL, 0, 0), 0, 2);
    t->type = clamp((int)SendDlgItemMessageW(hwnd, ID_TYPE, CB_GETCURSEL, 0, 0), 0, 1);
    if (t == &cur) return;
    if (selected() > 0) t->wait = readNum(ID_DELAY, MAXWAIT);
    refreshRow(selected());
}

// 1'in beklemesi yoktur; 1 seciliyken digerlerinin beklemesine dokunma
static void applyAll(void) {
    int s = selected();
    if (mode() == MODE_CURSOR || !target()) return;
    for (int i = 0; i < npts; i++) {
        pts[i].btn = pts[s].btn;
        pts[i].type = pts[s].type;
        if (s) pts[i].wait = pts[s].wait;
    }
    listChanged(s);
    status(save() ? L"Bütün yerler aynı ayara geçti." : L"Ayarlar kaydedilemedi.");
}

// Secili yeri listede yukari (-1) ya da asagi (+1) tasir, ayari da onunla gider.
// 1'in beklemesi olmadigindan 1 ile 2 yer degistirince bekleme 2'de kalir.
static void moveSpot(int d) {
    int s = selected(), t = s + d;
    Spot tmp;
    if (s < 0 || t < 0 || t >= npts) return;
    tmp = pts[s]; pts[s] = pts[t]; pts[t] = tmp;
    if (!s || !t) { int w = pts[s].wait; pts[s].wait = pts[t].wait; pts[t].wait = w; }
    listChanged(t);
    if (!IsWindowEnabled(H(d < 0 ? ID_UP : ID_DOWN))) SetFocus(H(ID_LIST));    // uca geldi, dugme kapandi
    if (save()) status(L"%d. yer %d. sıraya taşındı.", s + 1, t + 1);
    else status(L"Ayarlar kaydedilemedi.");
}

static LRESULT CALLBACK wndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        hwnd = w;
        for (int i = 0; i < NCTL; i++) {
            const Ctl *c = &ctls[i];
            hctl[i] = CreateWindowExW(0, c->cls, c->text, WS_CHILD | WS_VISIBLE | c->style, 0, 0, 0, 0,
                                      w, (HMENU)(INT_PTR)c->id, GetModuleHandleW(NULL), NULL);
        }
        SendDlgItemMessageW(w, ID_PNAME, EM_LIMITTEXT, NAMELEN - 1, 0);
        SendDlgItemMessageW(w, ID_DELAY, EM_LIMITTEXT, 7, 0);
        loadGlobal();
        fillCombo(ID_LANG, langNames, LANGS);
        SendDlgItemMessageW(w, ID_LANG, CB_SETCURSEL, lang, 0);
        setTexts();
        loadProfile();
        showProfiles();
        layout(GetDpiForWindow(w));
        updateEnabled();
        applyHotkey();
        return 0;

    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        if (id == ID_HOTKEY && code == EN_CHANGE) applyHotkey();
        else if (id == IDOK || id == IDCANCEL) endName(id == IDOK);
        else if (id == ID_PNAME && code == EN_KILLFOCUS) endName(TRUE);
        else if (id == ID_PROF && code == CBN_SELCHANGE) switchProfile((int)SendDlgItemMessageW(w, ID_PROF, CB_GETCURSEL, 0, 0));
        else if (id == ID_DELAY && code == EN_CHANGE) storeSpot();
        else if (id == ID_DELAY && code == EN_KILLFOCUS) save();
        else if ((id == ID_BTN || id == ID_TYPE) && code == CBN_SELCHANGE) { storeSpot(); save(); }
        else if (id == ID_LIST && code == LBN_SELCHANGE) updateEnabled();
        else if (id == ID_LANG && code == CBN_SELCHANGE) {
            lang = (int)SendDlgItemMessageW(w, ID_LANG, CB_GETCURSEL, 0, 0);
            setTexts();
            modeChanged();
            applyHotkey();
            save();
        }
        else if (code == BN_CLICKED && lp) {
            if (id == ID_START) start(FALSE);
            else if (id == ID_STOP) stop();
            else if (id == ID_ADD || (id == ID_CHANGE && selected() >= 0)) beginPick(id);
            else if (id == ID_DEL && selected() >= 0) {
                int s = selected();
                memmove(&pts[s], &pts[s + 1], (npts - s - 1) * sizeof *pts);
                npts--;
                listChanged(min(s, npts - 1));
                status(save() ? L"%d. yer silindi." : L"%d. yer silindi ama ayarlar kaydedilemedi.", s + 1);
            }
            else if (id == ID_ALL) applyAll();
            else if (id == ID_UP || id == ID_DOWN) moveSpot(id == ID_UP ? -1 : 1);
            else if (id == ID_GAME) {
                updateEnabled();
                if (CHECKED(ID_GAME)) status(L"Oyun modu: tuş her tıklamada %d ms basılı kalır.", max(1, readNum(ID_HOLD, 1000)));
                else ready();
            }
            else if (id == ID_PNEW) newProfile();
            else if (id == ID_PREN) beginName();
            else if (id == ID_PDEL) deleteProfile();
            else if (id >= ID_MCUR && id <= ID_MTRIG) modeChanged();
            else if (id == ID_RND || (id >= ID_REPN && id <= ID_REPINF)) updateEnabled();
        }
        return 0;
    }

    case WM_HOTKEY:
        if (wp == HK_ESC) { endPick(); status(L"Seçim iptal edildi."); }
        else if (worker) stop();
        else if (GetFocus() == H(ID_HOTKEY)) status(L"Kısayol kutusundasın. Önce pencerede boş bir yere tıkla.");
        else start(TRUE);
        return 0;

    case WM_PICKED: {
        int id = picking, i;
        if (!id) return 0;
        i = id == ID_ADD ? npts : selected();
        if (i < 0) { endPick(); return 0; }
        if (id == ID_ADD) {             // yeni yer, bir oncekinin ayariyla baslar
            static const Spot first = { { 0, 0 }, 50, 0, 0 };
            pts[npts++] = i ? pts[i - 1] : first;
        }
        pts[i].p.x = (int)wp;
        pts[i].p.y = (int)lp;
        endPick();
        listChanged(i);
        status(save() ? L"%d. yer: %d, %d" : L"%d. yer: %d, %d  (ayarlar kaydedilemedi)", i + 1, (int)wp, (int)lp);
        return 0;
    }

    case WM_TRIG:
        if (worker) ReleaseSemaphore(semTrig, 1, NULL);
        return 0;

    case WM_TIMER:
        if (worker && (clickCount || (skipped && cfg.mode != MODE_CURSOR)) && !IsIconic(w)) 
            status(skipped && cfg.mode != MODE_CURSOR ? L"Çalışıyor: %lld tıklama  (bu pencerenin altındaki yer atlandı)"
                                                      : L"Çalışıyor: %lld tıklama", clickCount);
        return 0;

    case WM_DONE:
        KillTimer(w, 1);
        setHook(FALSE);
        CloseHandle(worker);
        worker = NULL;
        updateEnabled();
        status(skipped && cfg.mode != MODE_CURSOR ? L"Durdu. Toplam %lld tıklama.  (bu pencerenin altındaki yer atlandı)"
                                                  : L"Durdu. Toplam %lld tıklama.", clickCount);
        return 0;

    case WM_DPICHANGED: {
        const RECT *r = (const RECT *)lp;
        SetWindowPos(w, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        layout(HIWORD(wp));
        updateMarks();
        return 0;
    }

    case WM_ACTIVATE:
        active = LOWORD(wp) != WA_INACTIVE;
        updateMarks();
        break;

    case WM_EXITSIZEMOVE:
        updateMarks();
        return 0;

    case WM_LBUTTONDOWN:            // bos yere tiklayinca kisayol kutusundan cik
        SetFocus(w);
        return 0;

    case WM_CTLCOLORSTATIC:         // beyaz zemin; kapali sayi kutulari gri kalsin
        for (int i = 0; i < _countof(editIds); i++)
            if (GetDlgCtrlID((HWND)lp) == editIds[i] || GetDlgCtrlID((HWND)lp) == ID_DELAY) return DefWindowProcW(w, msg, wp, lp);
        SetBkColor((HDC)wp, GetSysColor(COLOR_WINDOW));
        SetTextColor((HDC)wp, GetSysColor(COLOR_WINDOWTEXT));
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    case WM_CTLCOLORBTN:
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);

    case WM_ENDSESSION:
        if (wp) save();
        return 0;

    case WM_DESTROY:
        SetEvent(evStop);
        setHook(FALSE);
        if (worker) WaitForSingleObject(worker, 500);   // basili tus birakilmadan cikma
        save();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR cmd, int show) {
    static const wchar_t cls[] = APPID L"Wnd";
    (void)prev; (void)cmd;
    CreateMutexW(NULL, FALSE, APPID L"Tek");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND o = FindWindowW(cls, NULL);
        if (o) { ShowWindow(o, SW_RESTORE); SetForegroundWindow(o); }
        return 0;
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    // Pencere kucultulunce Windows zamanlayiciyi yavaslatmasin
    PROCESS_POWER_THROTTLING_STATE pt = { PROCESS_POWER_THROTTLING_CURRENT_VERSION,
        PROCESS_POWER_THROTTLING_EXECUTION_SPEED | PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION, 0 };
    SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &pt, sizeof pt);

    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    qpf = f.QuadPart;
    evStop = CreateEventW(NULL, TRUE, FALSE, NULL);
    semTrig = CreateSemaphoreW(NULL, 0, 1, NULL);   // surerken en fazla 1 tur sirada bekler
    timerHi = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    if (!timerHi) timerHi = CreateWaitableTimerW(NULL, FALSE, NULL);

    GetModuleFileNameW(NULL, iniPath, MAX_PATH);
    wchar_t *dot = wcsrchr(iniPath, L'.');
    if (dot) wcscpy_s(dot, 5, L".ini");

    INITCOMMONCONTROLSEX ic = { sizeof ic, ICC_STANDARD_CLASSES | ICC_HOTKEY_CLASS };
    InitCommonControlsEx(&ic);
    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = wndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = cls;
    RegisterClassW(&wc);
    WNDCLASSW mc = { 0 };
    mc.lpfnWndProc = markProc;
    mc.hInstance = inst;
    mc.lpszClassName = APPID L"Isaret";
    RegisterClassW(&mc);

    DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    if (!CreateWindowExW(0, cls, L"Çift Clicker", st, CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, NULL, NULL, inst, NULL)) return 1;
    // Boyut, pencerenin acildigi ekranin olcegine gore
    UINT dpi = GetDpiForWindow(hwnd);
    RECT r = { 0, 0, MulDiv(CLIENT_W, dpi, 96), MulDiv(CLIENT_H, dpi, 96) };
    AdjustWindowRectExForDpi(&r, st, FALSE, 0, dpi);
    SetWindowPos(hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    // Alttaki dugmeler ekranin disinda kalmasin
    MONITORINFO mi = { sizeof mi };
    GetWindowRect(hwnd, &r);
    GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    if (r.bottom > mi.rcWork.bottom)
        SetWindowPos(hwnd, NULL, r.left, max(mi.rcWork.top, r.top - (r.bottom - mi.rcWork.bottom)), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    ShowWindow(hwnd, show);

    MSG m;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if (IsDialogMessageW(hwnd, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return 0;
}
