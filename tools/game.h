// game.h -- what is particular to this game, for the C tools. tools/stabs.py has the same for the Python scripts: change both.
// Its name and its executable stand in config/game.json.

#ifndef HH_GAME_H
#define HH_GAME_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#define GAME_OLDER "the older build"    // what the comments at the places of config/older-tests.csv would call it. There is none

// The number of $f0 in the debug records. SN's compiler has six more special registers than Sony's in front of it.
#define GAME_FIRST_FLOAT 38

// The function behind the game's macro for memory. Its last parameter is the line, which is part of the code
#define GAME_ASSERT "dbg_allocate_memory_func"

#define GAME_SOURCE ".cpp"              // how the names of source files end

// The alignment of a type that has one of its own, or 0. No record says so: tools/stabs.py (Types.aligned) has the evidence.
static __attribute__((unused)) int game_alignment(const char *type)
{
    static const char *const aligned[] = {"sceVu0IVECTOR", "sceVu0FVECTOR", "sceVu0FMATRIX"};
    for (size_t i = 0; i < sizeof aligned / sizeof *aligned; i++) {
        if (!strcmp(type, aligned[i])) {
            return 16;
        }
    }
    return 0;
}

// Array types whose number in the records means the typedef wherever it occurs (own_number of tools/stabs.py). There is none
static __attribute__((unused)) int game_own_number(const char *type)
{
    (void) type;
    return 0;
}

// The type that a `void *` of the game points to in this function, or NULL
static __attribute__((unused)) const char *game_pointee(const char *file, const char *function, const char *expression)
{
    (void) file;
    (void) function;
    (void) expression;
    return NULL;
}

// A variable that one file defines as raw memory and others use as a structure: the type those others give it, or NULL
static __attribute__((unused)) const char *game_view(const char *file, const char *variable)
{
    (void) file;
    (void) variable;
    return NULL;
}

// Files of the game's folders that are public source. There is none
static __attribute__((unused)) int game_public(const char *source)
{
    (void) source;
    return 0;
}

// A symbol without what the compiler makes up anew each time: six random letters behind the file's name in _GLOBAL_$I$C__work_..._Game.cppjLaaaa, and the number of a
// structure without a name in start_tag__4$_88Ui, which becomes 3$_0. canonical() of tools/stabs.py is the same. The result can be kept.
static __attribute__((unused)) const char *game_symbol(const char *name)
{
    size_t n = strlen(name);
    if (!strncmp(name, "_GLOBAL_$", 9) && !strncmp(name + 10, "$C__work_", 9) && n > 29 && !strncmp(name + n - 10, ".cpp", 4)) {
        char *out = calloc(1, n);
        return out ? memcpy(out, name, n - 6) : name;
    }
    char *out = NULL, *to = NULL;
    for (const char *p = name; *p;) {                        // each number, "$_" and number becomes 3$_0
        size_t before = strspn(p, "0123456789"), after = before && p[before] == '$' && p[before + 1] == '_' ? strspn(p + before + 2, "0123456789") : 0;
        if (after && !out) {
            out = calloc(1, 2 * n + 1);
            if (!out) {
                return name;
            }
            to = out + (p - name);
            memcpy(out, name, (size_t) (p - name));
        }
        size_t step = after ? before + 2 + after : before ? before : 1;
        if (out) {
            memcpy(to, after ? "3$_0" : p, after ? 4 : step);
            to += after ? 4 : step;
        }
        p += step;
    }
    return out ? out : name;
}

// The spelling of a file under src/ that holds for the whole project: config/headers.csv has one for each file of the records. NULL for a file that isn't there
static __attribute__((unused)) const char *game_spelled(const char *path)
{
    static char **known;
    static int count = -1;
    if (count < 0) {
        char line[4096], name[4200] = "";
        ssize_t n = readlink("/proc/self/exe", name, 4000);
        for (int up = 0; n > 0 && up < 3; up++) {            // build/bin/match -> the project
            char *slash = strrchr(name, '/');
            if (slash) {
                *slash = 0;
            }
        }
        strcat(name, "/config/headers.csv");
        FILE *f = fopen(name, "r");
        f = f ? f : fopen("config/headers.csv", "r");
        count = 0;
        while (f && fgets(line, sizeof line, f)) {
            line[strcspn(line, ",\r\n")] = 0;
            char **more = realloc(known, ((size_t) count + 1) * sizeof *known);
            if (more) {
                known = more;
                known[count++] = strdup(line);
            }
        }
        if (f) {
            fclose(f);
        }
    }
    for (int i = 0; i < count; i++) {
        if (!strcasecmp(known[i], path)) {
            return known[i];
        }
    }
    return NULL;
}

// Where a source file of the debug records stands under src/, or NULL when it isn't one of the game's. src/ is the original's C:/work.
// The records spell one file in several ways (c:/work/GhostMaster/Game/actor.h, C:/work/GhostMaster/Shared/Managers/../UI/Items/Item.h). Windows doesn't tell them apart.
static __attribute__((unused)) const char *game_source(const char *folder, const char *src)
{
    static char *last, *result;                              // the same name comes again and again
    int whole = src[0] == '/' || src[0] == '\\' || (src[0] && src[1] == ':');
    char *p = malloc(strlen(folder) + strlen(src) + 2), *part[64], *out, *rest = NULL;
    int n = 0;
    if (!p) {
        return NULL;
    }
    sprintf(p, "%s%s", whole ? "" : folder, src);
    if (last && !strcmp(last, p)) {
        free(p);
        return result;
    }
    free(last);
    last = strdup(p);
    result = NULL;
    for (char *q = p; *q; q++) {
        *q = *q == '\\' ? '/' : *q;
    }
    int file = p[0] && p[strlen(p) - 1] != '/';
    for (char *q = strtok_r(p, "/", &rest); q && n < 64; q = strtok_r(NULL, "/", &rest)) {
        if (!strcmp(q, "..") && n) {
            n--;
        } else if (strcmp(q, ".")) {
            part[n++] = q;
        }
    }
    if (!file || n < 3 || strcasecmp(part[0], "C:") || strcasecmp(part[1], "work") || !(out = calloc(1, strlen(folder) + strlen(src) + 2))) {
        free(p);
        return NULL;
    }
    for (int i = 2; i < n; i++) {
        strcat(strcat(out, i > 2 ? "/" : ""), part[i]);
    }
    free(p);
    const char *spelled = game_spelled(out);
    result = spelled ? strdup(spelled) : out;
    return result;
}

// The same, but a file that isn't part of the project keeps the name it has in the records
static __attribute__((unused)) const char *file_name(const char *folder, const char *src)
{
    const char *own = game_source(folder, src);
    return own ? own : src;
}

#endif
