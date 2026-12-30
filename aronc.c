/* This compiles all .aron to a native program via C w/gcc */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif
static FILE *out;
static char vars[500][64]; static int nvars, depth;
static int indent[64], mark[64];
static const char *file; static int line;
static char params[16][64]; static int nparams;

static void fail(const char *m){ fprintf(stderr, "%s line %d: %s\n", file, line, m); exit(1); }
static int known(const char *n){ for (int i = 0; i < nvars; i++) if (!strcmp(vars[i], n)) return 1; return 0; }
static void declare(const char *n){ if (nvars == 500) fail("too many variables"); snprintf(vars[nvars++], 64, "%s", n); }
static int split(char *s, char sep, char **a, int max){
    int n = 0, d = 0; char q = 0;
    while (*s && n < max) {
        while (*s == ' ') s++;
        if (!*s) break;
        a[n++] = s;
        for (; *s; s++) {
            if (q) { if (*s == '\\' && s[1]) s++; else if (*s == q) q = 0; }
            else if (*s == '"' || *s == '\'') q = *s;
            else if (*s == '(' || *s == '[') d++;
            else if (*s == ')' || *s == ']') d--;
            else if (*s == sep && !d) { *s++ = 0; break; }
        }
    }
    return n;
}
static void statement(char *s){
    char copy[1024], *a[32], cmd[64] = "";
    size_t len = strlen(s);
    int block = len && s[len-1] == ':';
    if (block) s[--len] = 0;
    sscanf(s, "%63[A-Za-z0-9_]", cmd);
    char *rest = s + strlen(cmd); while (*rest == ' ') rest++;
    snprintf(copy, sizeof copy, "%s", rest);
    int n = split(copy, ' ', a, 32);
    int as = n >= 2 && !strcmp(a[n-2], "as");
    char *name = as ? a[n-1] : NULL;
    #define NEED(k) if (n < k) fail("command is missing something")

    if (*rest == '=' && rest[1] != '=') {
        if (!known(cmd)) {
            fprintf(out, "__typeof__(_Generic((%s), int: 0LL, default: ((void)0, (%s)))) %s;", rest+1, rest+1, s);
            declare(cmd);
        }
        else fprintf(out, "%s;", s);
    }
    else if (!strcmp(cmd, "say")) {
        char *p[32]; int k = split(rest, ',', p, 32);
        for (int i = 0; i < k; i++) fprintf(out, "ar_say(%s); ", p[i]);
        fprintf(out, "putchar('\\n');");
    }
    else if (!strcmp(cmd, "def")) {
        char *open = strchr(rest, '('), *end = strrchr(rest, ')');
        if (!block || !open || !end) fail("use: def name(a, b):");
        *open = 0; *end = 0;
        char *w[3]; int k = split(rest, ' ', w, 3);
        if (k < 1 || k > 2) fail("bad function name");
        const char *rt = "num";
        if (k == 2) rt = !strcmp(w[0], "text") ? "char *" : !strcmp(w[0], "dec") ? "double" : !strcmp(w[0], "none") ? "void" : NULL;
        if (!rt) fail("return type must be text, dec or none");
        fprintf(out, "%s %s(", rt, w[k-1]);
        char *p[16]; int np = split(open+1, ',', p, 16);
        nparams = 0;
        for (int i = 0; i < np; i++) {
            char *t[2]; int m = split(p[i], ' ', t, 2);
            if (!m) continue;
            const char *ty = "num", *pn = t[m-1];
            if (m == 2) ty = !strcmp(t[0], "text") ? "const char *" : !strcmp(t[0], "dec") ? "double" : !strcmp(t[0], "list") ? "list" : !strcmp(t[0], "texts") ? "texts" : !strcmp(t[0], "dict") ? "dict" : "num";
            fprintf(out, "%s%s %s", nparams ? ", " : "", ty, pn);
            snprintf(params[nparams++], 64, "%s", pn);
        }
        fprintf(out, "%s)", nparams ? "" : "void");
    }
    else if (!strcmp(cmd, "stop")) fprintf(out, "exit(0);");
    else if (!strcmp(cmd, "return")) fprintf(out, "return %s;", rest);
    else if (!strcmp(cmd, "for")) {
        char v[64], *eq = strchr(rest, '='), *to = strstr(rest, " to ");
        if (!block || !eq || !to || sscanf(rest, "%63[A-Za-z0-9_]", v) != 1) fail("use: for i = 1 to 10:");
        *to = 0;
        char *step = strstr(to+4, " step ");
        if (step) {
            *step = 0;
            fprintf(out, "for (num %s = %s, _e%d = %s, _s%d = %s; _s%d > 0 ? %s <= _e%d : _s%d < 0 && %s >= _e%d; %s += _s%d)",
                    v, eq+1, line, to+4, line, step+6, line, v, line, line, v, line, v, line);
        } else
        fprintf(out, "for (num %s = %s, _e%d = %s; %s <= _e%d; %s++)", v, eq+1, line, to+4, v, line, v);
    }
    else if (!strcmp(cmd, "ask")) {
        if (!as) fail("use: ask \"question\" as name");
        if (!known(name)) { fprintf(out, "char *"); declare(name); }
        fprintf(out, "%s = input(%s);", name, a[0]);
    }
    else if (!strcmp(cmd, "if")) fprintf(out, "if (%s)", rest);
    else if (!strcmp(cmd, "elif")) fprintf(out, "else if (%s)", rest);
    else if (!strcmp(cmd, "else")) fprintf(out, "else");
    else if (!strcmp(cmd, "while")) fprintf(out, "while (%s)", rest);
    else if (!strcmp(cmd, "forever")) fprintf(out, "for (;;)");
    else if (!strcmp(cmd, "repeat")) fprintf(out, "for (long long _i%d = %s; _i%d > 0; _i%d--)", line, rest, line, line);
    else if (!strcmp(cmd, "break") || !strcmp(cmd, "continue")) fprintf(out, "%s;", cmd);
    else if (!strcmp(cmd, "public")) fprintf(out, "ar_host = \"0.0.0.0\";");
    else if (!strcmp(cmd, "wait")) fprintf(out, "ar_sleep(%s);", rest);
    else if (!strcmp(cmd, "connect") || !strcmp(cmd, "udp")) {
        NEED(4); if (!as) fail("add: as name");
        fprintf(out, "%s%s = ar_open(%s, %s, %s);", known(name) ? "" : "sock ", name, a[0], a[1], *cmd == 'u' ? "SOCK_DGRAM" : "SOCK_STREAM");
        fprintf(out, " "); 
        if (!known(name)) declare(name);
    }
    else if (!strcmp(cmd, "send")) { NEED(2); fprintf(out, "ar_send(%s, %s);", a[0], rest + strlen(a[0]) + 1); }
    else if (!strcmp(cmd, "recv")) {
        NEED(3); if (!as) fail("add: as name");
        if (!known(name)) { fprintf(out, "char %s[4096]; ", name); declare(name); }
        fprintf(out, "ar_recv(%s, %s, sizeof %s);", a[0], name, name);
    }
    else if (!strcmp(cmd, "close")) { NEED(1); fprintf(out, "ar_close(%s);", a[0]); }
    else if (!strcmp(cmd, "serve")) {
        NEED(3); if (!as || !block) fail("use: serve PORT as name:");
        fprintf(out, "for (sock _l = ar_listen(%s), %s; (%s = accept(_l, 0, 0)) != BAD; ar_close(%s))", a[0], name, name, name);
        declare(name);
    }
    else if (!strcmp(cmd, "scan")) {
        NEED(3);
        fprintf(out, "for (int _p = %s; _p <= %s; _p++) if (up(%s, _p)) printf(\"open %%d\\n\", _p);", a[1], a[2], a[0]);
    }
    else fprintf(out, "%s;", s);
    fprintf(out, block ? " {\n" : "\n");
}

static void explain(const char *log){
    FILE *f = fopen(log, "r"); char l[2000]; int shown = 0, last = -1;
    while (f && fgets(l, sizeof l, f) && shown < 5) {
        char *e = strstr(l, "error: "); if (!e) continue;
        int n = 0; char *p = strstr(l, ".aron:");
        if (p) n = atoi(p + 6);
        if (n && n == last) continue;
        last = n;
        char *m = e + 7; m[strcspn(m, "\r\n")] = 0;
        char name[100] = ""; char *q = m; while (*q && *q != '\'' && (unsigned char)*q != 0xE2) q++;
        if (*q) { q += *q == '\'' ? 1 : 3; int i = 0; while (*q && *q != '\'' && (unsigned char)*q != 0xE2 && i < 99) name[i++] = *q++; name[i] = 0; }
        if (n) fprintf(stderr, "%s line %d: ", file, n); else fprintf(stderr, "%s: ", file);
        if (strstr(m, "ARON_MISMATCH")) fputs("aronc and aron.h are different versions. Reinstall ARON into a clean folder.\n", stderr);
        else if (strstr(m, "implicit declaration")) fprintf(stderr, "unknown function '%s'\n", name);
        else if (strstr(m, "undeclared")) fprintf(stderr, "'%s' has no value yet (check the spelling)\n", name);
        else if (strstr(m, "expected")) fputs("this line is not written correctly (check brackets, quotes and ':')\n", stderr);
        else if (strstr(m, "makes") || strstr(m, "incompatible")) fputs("text and number are mixed up here\n", stderr);
        else fprintf(stderr, "%s\n", m);
        shown++;
    }
    if (f) fclose(f);
    if (!shown) fputs("build failed: the C compiler could not be run. Keep the w64devkit folder beside aronc.exe.\n", stderr);
}
int main(int argc, char **argv){
    int build = 0, hold = 0, check = 0;
    if (argc == 2 && !strcmp(argv[1], "--version")) { puts("ARON 1.3"); return 0; }
    if (argc < 2) {
        puts("ARON\n  aron file.aron             run it\n  aron file.aron --compile   build an exe, do not run\n  aron file.aron --check     look for mistakes only\n  aron --version");
        return 1;
    }
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "--compile")) build = 1;
        else if (!strcmp(argv[i], "--check")) check = 1;
        else if (!strcmp(argv[i], "--hold")) hold = 1;
        else { fprintf(stderr, "unknown option: %s\n", argv[i]); return 1; }
    }
    file = argv[1];
    size_t len = strlen(file);
    if (len < 6 || len > 850 || strcmp(file + len - 5, ".aron")) { fputs("file must end in .aron\n", stderr); return 1; }
    FILE *in = fopen(file, "r"); if (!in) { perror(file); return 1; }
    char base[900], cfile[1200], exe[1200], dir[960], cmd[4000], buf[1024];
    snprintf(base, sizeof base, "%.*s", (int)(len - 5), file);
#ifdef _WIN32
    GetModuleFileNameA(NULL, dir, sizeof dir);
    char tmp[600]; GetTempPathA(sizeof tmp, tmp);
    if (build) snprintf(exe, sizeof exe, "%s.exe", base);
    else snprintf(exe, sizeof exe, "%saron-%lu.exe", tmp, GetCurrentProcessId());
#else
    snprintf(dir, sizeof dir, "%s", argv[0]);
    if (build) snprintf(exe, sizeof exe, "%s.out", base);
    else snprintf(exe, sizeof exe, "/tmp/aron-%ld.out", (long)getpid());
#endif
    snprintf(cfile, sizeof cfile, "%s.c", exe);
    char *slash = dir + strlen(dir); while (slash > dir && *slash != '/' && *slash != '\\') slash--;
    if (slash == dir) strcpy(dir, "."); else *slash = 0;
    const char *leaf = file + len;
    while (leaf > file && leaf[-1] != '/' && leaf[-1] != '\\') leaf--;
    out = fopen(cfile, "w"); if (!out) { perror(cfile); return 1; }
    fprintf(out, "#include \"aron.h\"\n#if ARON_VERSION != 13\n#error ARON_MISMATCH\n#endif\nint main(void) {\nar_init();\n");
    while (fgets(buf, sizeof buf, in)) {
        line++;
        char q = 0, *p;
        for (p = buf; *p; p++) {
            if (q) { if (*p == '\\' && p[1]) p++; else if (*p == q) q = 0; }
            else if (*p == '"' || *p == '\'') q = *p;
            else if (*p == '#') break;
        }
        *p = 0;
        while (p > buf && isspace((unsigned char)p[-1])) *--p = 0;
        char *s = buf; int col = 0;
        while (*s == ' ' || *s == '\t') col += *s++ == '\t' ? 4 : 1;
        if (!*s) continue;
        while (col < indent[depth]) { nvars = mark[depth--]; fprintf(out, "}\n"); }
        if (col > indent[depth]) {
            if (depth == 63) fail("blocks nested too deep");
            indent[++depth] = col; mark[depth] = nvars;
            while (nparams) declare(params[--nparams]);
        }
        fprintf(out, "#line %d \"%s\"\n", line, leaf);
        statement(s);
    }
    while (depth--) fprintf(out, "}\n");
    fprintf(out, "return 0;\n}\n"); fclose(out); fclose(in);
    char cc[1000] = "gcc";
#ifdef _WIN32
    char own[960]; snprintf(own, sizeof own, "%s\\w64devkit\\bin\\gcc.exe", dir);
    if (GetFileAttributesA(own) != INVALID_FILE_ATTRIBUTES) {
        static char path[33000];
        const char *old = getenv("PATH");
        snprintf(path, sizeof path, "PATH=%s\\w64devkit\\bin;%s", dir, old ? old : "");
        _putenv(path);
    }
#endif
    char log[1300]; snprintf(log, sizeof log, "%s.log", cfile);
    snprintf(cmd, sizeof cmd, "%s %s -Werror=implicit-function-declaration -Werror=int-conversion -Werror=incompatible-pointer-types -I\"%s\" -o \"%s\" \"%s\""
#ifdef _WIN32
        " -static -lws2_32"
#endif
        " -lm 2>\"%s\""
        , cc, check ? "-fsyntax-only" : "-O2 -s", dir, exe, cfile, log);
    int code = system(cmd);
    if (code) explain(log);
    remove(log);
    remove(cfile);
    if (code) code = 1;
    else if (check) puts("no mistakes found");
    else if (build) {
#ifdef _WIN32
        char full[1200]; GetFullPathNameA(exe, sizeof full, full, NULL);
        printf("compiled to %s\n", full);
#else
        printf("compiled to %s\n", exe);
#endif
    } else {
#ifdef _WIN32
        snprintf(cmd, sizeof cmd, "\"\"%s\"\"", exe);
#else
        snprintf(cmd, sizeof cmd, "\"%s\"", exe);
#endif
        code = system(cmd) != 0;
        remove(exe);
    }
#ifdef _WIN32
    DWORD ids[4];
    if (hold && GetConsoleProcessList(ids, 4) <= 2) { puts(""); system("pause"); }
#endif
    (void)hold;
    return code;
}
