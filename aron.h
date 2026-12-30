#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iso646.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET sock;
#define BAD INVALID_SOCKET
#define ar_close closesocket
static void ar_sleep(double s){ Sleep((DWORD)(s*1000)); }
#else
#include <unistd.h>
#include <signal.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
typedef int sock;
#define BAD (-1)
#define ar_close close
static void ar_sleep(double s){ usleep((useconds_t)(s*1e6)); }
#endif

static const char *ar_host = "127.0.0.1";
static void ar_init(void){
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);
#else
    signal(SIGPIPE, SIG_IGN);
#endif
    setvbuf(stdout, NULL, _IONBF, 0);
}
static void ar_die(const char *m){ fprintf(stderr, "[aron] %s failed\n", m); exit(1); }

static struct addrinfo *ar_addr(const char *host, int port, int type){
    struct addrinfo h, *r; char p[16];
    memset(&h, 0, sizeof h); h.ai_family = AF_INET; h.ai_socktype = type;
    snprintf(p, sizeof p, "%d", port);
    return getaddrinfo(host, p, &h, &r) ? NULL : r;
}
static sock ar_open(const char *host, int port, int type){
    struct addrinfo *a = ar_addr(host, port, type);
    if (!a) ar_die("name lookup");
    sock s = socket(a->ai_family, a->ai_socktype, 0);
    if (s == BAD || connect(s, a->ai_addr, (int)a->ai_addrlen)) ar_die("connect");
    freeaddrinfo(a); return s;
}
static sock ar_listen(int port){
    struct addrinfo *a = ar_addr(ar_host, port, SOCK_STREAM);
    if (!a) ar_die("listen address");
    sock s = socket(a->ai_family, a->ai_socktype, 0);
#ifndef _WIN32
    int on = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
#endif
    if (s == BAD || bind(s, a->ai_addr, (int)a->ai_addrlen) || listen(s, 64)) ar_die("listen");
    freeaddrinfo(a);
    printf("[aron] listening on %s:%d\n", ar_host, port); return s;
}
static void ar_send(sock s, const char *d){
    size_t n = strlen(d);
    while (n) { int k = send(s, d, (int)n, 0); if (k <= 0) return; d += k; n -= k; }
}
static void ar_recv(sock s, char *buf, int size){
    int n = recv(s, buf, size - 1, 0); buf[n > 0 ? n : 0] = 0;
}
static int up(const char *host, int port){
    struct addrinfo *a = ar_addr(host, port, SOCK_STREAM);
    if (!a) return 0;
    sock s = socket(a->ai_family, a->ai_socktype, 0); int ok = 0;
#ifdef _WIN32
    u_long nb = 1; ioctlsocket(s, FIONBIO, &nb);
#else
    struct timeval limit = {0, 500000};
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof limit);
#endif
    if (!connect(s, a->ai_addr, (int)a->ai_addrlen)) ok = 1;
#ifdef _WIN32
    else {
        fd_set w; struct timeval t = {0, 500000}; FD_ZERO(&w); FD_SET(s, &w);
        ok = select(0, NULL, &w, NULL, &t) == 1;
    }
#endif
    ar_close(s); freeaddrinfo(a); return ok;
}
static int is(const char *a, const char *b){ return !strcmp(a, b); }
static int has(const char *a, const char *b){ return strstr(a, b) != NULL; }
static void ar_ps(const char *s){ printf("%s ", s); }
static void ar_pi(long long v){ printf("%lld ", v); }
static void ar_pf(double v){ printf("%g ", v); }
#define ar_say(x) _Generic((x), char*: ar_ps, const char*: ar_ps, float: ar_pf, double: ar_pf, default: ar_pi)(x)

#include <math.h>
#include <time.h>
#include <ctype.h>
typedef long long num;
static char *ar_new(size_t n){ char *p = calloc(n + 1, 1); if (!p) ar_die("memory"); return p; }
static char *ar_cut(const char *s, size_t n){ char *p = ar_new(n); memcpy(p, s, n); return p; }
static num len(const char *s){ return (num)strlen(s); }
static char *join(const char *a, const char *b){ char *p = ar_new(strlen(a)+strlen(b)); strcpy(p, a); strcat(p, b); return p; }
static char *sub(const char *s, num at, num n){ num l = len(s); if (at < 0) at += l; if (at < 0) at = 0; if (at > l) at = l; if (n < 0) n = 0; if (n > l-at) n = l-at; return ar_cut(s+at, n); }
static char *upper(const char *s){ char *p = ar_cut(s, strlen(s)); for (char *c = p; *c; c++) *c = toupper((unsigned char)*c); return p; }
static char *lower(const char *s){ char *p = ar_cut(s, strlen(s)); for (char *c = p; *c; c++) *c = tolower((unsigned char)*c); return p; }
static char *trim(const char *s){ while (isspace((unsigned char)*s)) s++; size_t n = strlen(s); while (n && isspace((unsigned char)s[n-1])) n--; return ar_cut(s, n); }
static char *reverse(const char *s){ size_t n = strlen(s); char *p = ar_new(n); for (size_t i = 0; i < n; i++) p[i] = s[n-1-i]; return p; }
static char *times(const char *s, num k){ size_t n = strlen(s); if (k < 0) k = 0; char *p = ar_new(n*k); for (num i = 0; i < k; i++) memcpy(p+i*n, s, n); return p; }
static num find(const char *s, const char *f){ const char *p = strstr(s, f); return p ? p - s : -1; }
static num count(const char *s, const char *f){ num c = 0; size_t n = strlen(f); if (!n) return 0; while ((s = strstr(s, f))) { c++; s += n; } return c; }
static char *replace(const char *s, const char *a, const char *b){ size_t la = strlen(a), lb = strlen(b); if (!la) return ar_cut(s, strlen(s)); char *p = ar_new(strlen(s) + count(s, a)*lb), *o = p; while (*s) { if (!strncmp(s, a, la)) { memcpy(o, b, lb); o += lb; s += la; } else *o++ = *s++; } return p; }
static int starts(const char *s, const char *f){ return !strncmp(s, f, strlen(f)); }
static int ends(const char *s, const char *f){ size_t a = strlen(s), b = strlen(f); return a >= b && !strcmp(s+a-b, f); }
static num parts(const char *s, const char *sep){ return *s ? count(s, sep) + 1 : 0; }
static char *part(const char *s, const char *sep, num i){ size_t n = strlen(sep); if (i < 0 || !n) return ar_new(0); const char *e; while ((e = strstr(s, sep))) { if (!i--) return ar_cut(s, e-s); s = e + n; } return i ? ar_new(0) : ar_cut(s, strlen(s)); }
static num code(const char *s){ return (unsigned char)*s; }
static char *letter(num c){ char *p = ar_new(1); *p = (char)c; return p; }
/* the convert */
static num number(const char *s){ return strtoll(s, NULL, 10); }
static double decimal(const char *s){ return strtod(s, NULL); }
static char *ar_ti(num v){ char b[32]; snprintf(b, sizeof b, "%lld", v); return ar_cut(b, strlen(b)); }
static char *ar_tf(double v){ char b[64]; snprintf(b, sizeof b, "%g", v); return ar_cut(b, strlen(b)); }
#define text(x) _Generic((x), float: ar_tf, double: ar_tf, default: ar_ti)(x)
static char *fixed(double v, num places){ char b[400]; snprintf(b, sizeof b, "%.*f", (int)places, v); return ar_cut(b, strlen(b)); }
/* the math */
static num mod(num a, num b){ return b ? ((a % b) + b) % b : 0; }
static num lowest(num a, num b){ return a < b ? a : b; }
static num highest(num a, num b){ return a > b ? a : b; }
static num clamp(num v, num lo, num hi){ return lowest(highest(v, lo), hi); }
static num gcd(num a, num b){ while (b) { num t = a % b; a = b; b = t; } return llabs(a); }
static num power(num a, num b){ num r = 1; while (b-- > 0) r *= a; return r; }
static int even(num a){ return !(a & 1); }
static int odd(num a){ return a & 1; }
static int prime(num n){ if (n < 2) return 0; for (num i = 2; i <= n/i; i++) if (n % i == 0) return 0; return 1; }
static num dice(num lo, num hi){ static int s; if (!s) { srand((unsigned)time(NULL)); s = 1; } return hi < lo ? lo : lo + rand() % (hi-lo+1); }
/* time and system */
static num now(void){ return (num)time(NULL); }
static char *today(const char *fmt){ char b[128] = ""; time_t t = time(NULL); strftime(b, sizeof b, fmt, localtime(&t)); return ar_cut(b, strlen(b)); }
static char *env(const char *n){ const char *v = getenv(n); if (!v) v = ""; return ar_cut(v, strlen(v)); }
static num run(const char *c){ return system(c); }
static char *input(const char *prompt){ char b[4096] = ""; printf("%s", prompt); if (!fgets(b, sizeof b, stdin)) b[0] = 0; b[strcspn(b, "\r\n")] = 0; return ar_cut(b, strlen(b)); }
/* files and shit */
static int exists(const char *f){ FILE *h = fopen(f, "rb"); if (h) fclose(h); return h != NULL; }
static char *readfile(const char *f){ FILE *h = fopen(f, "rb"); if (!h) return ar_new(0); size_t n = 0, cap = 4096, k; char *p = malloc(cap); while (p && (k = fread(p+n, 1, cap-n-1, h))) { n += k; if (cap-n < 2) p = realloc(p, cap *= 2); } fclose(h); if (!p) ar_die("memory"); p[n] = 0; return p; }
static void ar_put(const char *f, const char *s, const char *mode){ FILE *h = fopen(f, mode); if (!h) ar_die("file write"); fputs(s, h); fclose(h); }
static void writefile(const char *f, const char *s){ ar_put(f, s, "wb"); }
static void addfile(const char *f, const char *s){ ar_put(f, s, "ab"); }
static void deletefile(const char *f){ remove(f); }
/* lists of numbers */
typedef struct { num *v; num n, cap; } *list;
static list newlist(void){ list l = calloc(1, sizeof *l); if (!l) ar_die("memory"); return l; }
static void push(list l, num x){ if (l->n == l->cap) { l->cap = l->cap*2 + 8; l->v = realloc(l->v, l->cap*sizeof *l->v); if (!l->v) ar_die("memory"); } l->v[l->n++] = x; }
static num ar_at(list l, num i){ if (i < 0 || i >= l->n) ar_die("list position"); return i; }
static num item(list l, num i){ return l->v[ar_at(l, i)]; }
static void setitem(list l, num i, num x){ l->v[ar_at(l, i)] = x; }
static num size(list l){ return l->n; }
static num pop(list l){ if (!l->n) ar_die("pop from empty list"); return l->v[--l->n]; }
static num total(list l){ num s = 0; for (num i = 0; i < l->n; i++) s += l->v[i]; return s; }
static int ar_cmp(const void *a, const void *b){ num x = *(const num*)a, y = *(const num*)b; return (x > y) - (x < y); }
static void sort(list l){ if (l->n) qsort(l->v, l->n, sizeof *l->v, ar_cmp); }
static num smallest(list l){ num m = item(l, 0); for (num i = 1; i < l->n; i++) m = lowest(m, l->v[i]); return m; }
static num biggest(list l){ num m = item(l, 0); for (num i = 1; i < l->n; i++) m = highest(m, l->v[i]); return m; }
static num where(list l, num x){ for (num i = 0; i < l->n; i++) if (l->v[i] == x) return i; return -1; }
static char *ar_showl(list l){ char *s = "["; for (num i = 0; i < l->n; i++) s = join(join(s, i ? ", " : ""), ar_ti(l->v[i])); return join(s, "]"); }
#define ARON_VERSION 13
#ifdef _WIN32
#include <conio.h>
static char *key(void){
    if (!_kbhit()) return ar_new(0);
    int c = _getch();
    if (c == 0 || c == 224) { c = _getch(); const char *k = c == 72 ? "up" : c == 80 ? "down" : c == 75 ? "left" : c == 77 ? "right" : ""; return ar_cut(k, strlen(k)); }
    return letter(c);
}
static void ar_vt(void){ HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE); DWORD m; if (GetConsoleMode(h, &m)) SetConsoleMode(h, m | 4); }
#else
#include <termios.h>
static struct termios ar_old; static int ar_raw;
static void ar_restore(void){ if (ar_raw) tcsetattr(0, TCSANOW, &ar_old); ar_raw = 0; }
static char *key(void){
    if (!ar_raw && isatty(0)) { tcgetattr(0, &ar_old); struct termios t = ar_old; t.c_lflag &= ~(ICANON | ECHO); tcsetattr(0, TCSANOW, &t); ar_raw = 1; atexit(ar_restore); }
    fd_set r; struct timeval z = {0, 0}; FD_ZERO(&r); FD_SET(0, &r);
    if (select(1, &r, NULL, NULL, &z) != 1) return ar_new(0);
    char b[8] = ""; if (read(0, b, sizeof b - 1) <= 0) return ar_new(0);
    if (b[0] == 27 && b[1] == '[') { const char *k = b[2] == 'A' ? "up" : b[2] == 'B' ? "down" : b[2] == 'D' ? "left" : b[2] == 'C' ? "right" : ""; return ar_cut(k, strlen(k)); }
    return ar_cut(b, 1);
}
static void ar_vt(void){}
#endif
static void clear(void){ ar_vt(); printf("\033[2J\033[H"); }
static void at(num x, num y){ ar_vt(); printf("\033[%lld;%lldH", y + 1, x + 1); }
static void draw(const char *s){ printf("%s", s); }
static void color(const char *c){
    const char *n[] = {"black","red","green","yellow","blue","magenta","cyan","white"}; ar_vt();
    for (int i = 0; i < 8; i++) if (!strcmp(c, n[i])) { printf("\033[%dm", 30 + i); return; }
    printf("\033[0m");
}

typedef struct { char **v; num n, cap; } *texts;
typedef struct { texts k, v; } *dict;
static char *ar_copy(const char *s){ return ar_cut(s, strlen(s)); }
static texts newtexts(void){ texts t = calloc(1, sizeof *t); if (!t) ar_die("memory"); return t; }
static void ar_pusht(texts t, const char *s){ if (t->n == t->cap) { t->cap = t->cap*2 + 8; t->v = realloc(t->v, t->cap*sizeof *t->v); if (!t->v) ar_die("memory"); } t->v[t->n++] = ar_copy(s); }
static num ar_tpos(texts t, num i){ if (i < 0 || i >= t->n) ar_die("list position"); return i; }
static char *ar_itemt(texts t, num i){ return t->v[ar_tpos(t, i)]; }
static void ar_sett(texts t, num i, const char *s){ t->v[ar_tpos(t, i)] = ar_copy(s); }
static char *ar_popt(texts t){ if (!t->n) ar_die("pop from empty list"); return t->v[--t->n]; }
static num ar_sizet(texts t){ return t->n; }
static int ar_scmp(const void *a, const void *b){ return strcmp(*(char*const*)a, *(char*const*)b); }
static void ar_sortt(texts t){ if (t->n) qsort(t->v, t->n, sizeof *t->v, ar_scmp); }
static num ar_wheret(texts t, const char *s){ for (num i = 0; i < t->n; i++) if (!strcmp(t->v[i], s)) return i; return -1; }
static char *ar_showt(texts t){ char *s = "["; for (num i = 0; i < t->n; i++) s = join(join(s, i ? ", " : ""), t->v[i]); return join(s, "]"); }
static texts split(const char *s, const char *sep){ texts t = newtexts(); num n = parts(s, sep); for (num i = 0; i < n; i++) ar_pusht(t, part(s, sep, i)); return t; }
static char *glue(texts t, const char *sep){ char *s = ""; for (num i = 0; i < t->n; i++) s = join(join(s, i ? sep : ""), t->v[i]); return ar_copy(s); }
static char *choose(texts t){ return t->n ? t->v[dice(0, t->n-1)] : ar_new(0); }
static dict newdict(void){ dict d = malloc(sizeof *d); if (!d) ar_die("memory"); d->k = newtexts(); d->v = newtexts(); return d; }
static void put(dict d, const char *k, const char *v){ num i = ar_wheret(d->k, k); if (i < 0) { ar_pusht(d->k, k); ar_pusht(d->v, v); } else ar_sett(d->v, i, v); }
static char *get(dict d, const char *k){ num i = ar_wheret(d->k, k); return i < 0 ? ar_new(0) : d->v->v[i]; }
static int haskey(dict d, const char *k){ return ar_wheret(d->k, k) >= 0; }
static void drop(dict d, const char *k){ num i = ar_wheret(d->k, k); if (i < 0) return; for (; i < d->k->n-1; i++) { d->k->v[i] = d->k->v[i+1]; d->v->v[i] = d->v->v[i+1]; } d->k->n--; d->v->n--; }
static texts keys(dict d){ texts t = newtexts(); for (num i = 0; i < d->k->n; i++) ar_pusht(t, d->k->v[i]); return t; }
static num ar_sized(dict d){ return d->k->n; }
#define push(l, x) _Generic((l), list: push, texts: ar_pusht)(l, x)
#define item(l, i) _Generic((l), list: item, texts: ar_itemt)(l, i)
#define setitem(l, i, x) _Generic((l), list: setitem, texts: ar_sett)(l, i, x)
#define pop(l) _Generic((l), list: pop, texts: ar_popt)(l)
#define sort(l) _Generic((l), list: sort, texts: ar_sortt)(l)
#define where(l, x) _Generic((l), list: where, texts: ar_wheret)(l, x)
#define size(l) _Generic((l), list: size, texts: ar_sizet, dict: ar_sized)(l)
#define show(l) _Generic((l), list: ar_showl, texts: ar_showt)(l)
static num absolute(num a){ return llabs(a); }
static char *title(const char *s){ char *p = ar_copy(s); for (size_t i = 0; p[i]; i++) p[i] = (!i || p[i-1] == ' ') ? toupper((unsigned char)p[i]) : tolower((unsigned char)p[i]); return p; }
static char *padleft(const char *s, num w, const char *c){ char *r = ar_copy(s); while (*c && len(r) < w) r = join(sub(c, 0, 1), r); return r; }
static char *padright(const char *s, num w, const char *c){ char *r = ar_copy(s); while (*c && len(r) < w) r = join(r, sub(c, 0, 1)); return r; }
static int isnumber(const char *s){ char *e; strtod(s, &e); return e != s && !*e; }
