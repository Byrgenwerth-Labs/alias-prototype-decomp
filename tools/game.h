// game.h -- what is particular to this game, for the C tools. tools/stabs.py has the same for the Python scripts: change both.
// Its name and its executable stand in config/game.json.

#ifndef HH_GAME_H
#define HH_GAME_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define GAME_OLDER "the older build"    // what the comments at the places of config/older-tests.csv would call it. There is none so far

// The number of $f0 in the debug records: SN's compiler has six more special registers than Sony's early ones in front of it. Floats of functions stand in 38 to 67
#define GAME_FIRST_FLOAT 38

// The encoding of the game's texts, as iconv calls it. src/ is UTF-8; config/toolchain.json ("encoding") has Python's name for the same
#define GAME_ENCODING "CP1252"

// The bytes of the character at s
static __attribute__((unused)) int game_character(const unsigned char *s)
{
    (void) s;
    return 1;
}

// The function behind the game's assert macro. It has none
#define GAME_ASSERT ""

// The alignment of a type that has one of its own, or 0. No record says so: tools/extract.py (ALIGNED) has the evidence.
static __attribute__((unused)) int game_alignment(const char *type)
{
    return !strcmp(type, "sQtn") || !strcmp(type, "sVec4") || !strcmp(type, "sMat44") ? 16 : 0;
}

// The header that a file includes in place of common.h because of a type in its debug info, or NULL
static __attribute__((unused)) const char *game_header(const char *file, const char *type)
{
    (void) file;
    (void) type;
    return NULL;
}

// A variable that one file defines as raw memory and others use as a structure: the type those others give it, or NULL
static __attribute__((unused)) const char *game_view(const char *file, const char *variable)
{
    (void) file;
    (void) variable;
    return NULL;
}

// The type that a `void *` of the game points to in this file, or NULL
static __attribute__((unused)) const char *game_pointee(const char *file, const char *expression)
{
    (void) file;
    (void) expression;
    return NULL;
}

// Expressions for which include/library.h has a macro of ours: {what a draft would say, the macro}, the longest first
static __attribute__((unused)) const char *const game_phrase[][2] = {
    {NULL, NULL}
};

// The folder of the game on the disk of the original, as game_source() writes it. src/ is this folder
#define GAME_TOP "/C:/code/"

// Where a source file of the debug records stands under src/, or NULL when it isn't part of this project. Everything was compiled in C:\\code\\Arden\\GAME\\shell, so
// a file is named relative to that: ../../game/AI/src/thug.c is Arden/game/AI/src/thug.c, and ../../../Core/game/anim/src/anim.c is Core/game/anim/src/anim.c.
//
// Not part of it: Sony's libraries, newlib and the compiler's own, which have other folders (README.md).
static __attribute__((unused)) const char *game_source(const char *folder, const char *src)
{
    // Windows doesn't tell capital letters from small ones, and the original's headers were named in small ones
    static const char *const folders[][2] = {
        {"Arden/game/bcworld/", "Arden/game/BCWorld/"}, {"Arden/game/sfx/", "Arden/game/SFX/"}, {"Arden/game/portals/", "Arden/game/PORTALS/"}
    };
    char *p = malloc(strlen(folder) + strlen(src) + 2), *part[64], *out;
    size_t top = strlen(GAME_TOP), last = strlen(src);
    int n = 0;
    if (!p || last < 3 || (strcmp(src + last - 2, ".c") && strcmp(src + last - 2, ".h"))) {
        return NULL;
    }
    sprintf(p, "%s%s", src[0] == '/' ? "" : folder, src);
    for (char *q = p; *q; q++) {
        *q = *q == '\\' ? '/' : *q;
    }
    out = calloc(strlen(p) + 2, 1);
    for (char *q = strtok(p, "/"); q && n < 64; q = strtok(NULL, "/")) {
        if (!strcmp(q, "..") && n) {
            n--;
        } else if (strcmp(q, ".")) {
            part[n++] = q;
        }
    }
    for (int i = 0; out && i < n; i++) {
        strcat(strcat(out, "/"), part[i]);
    }
    if (!out || strncmp(out, GAME_TOP, top)) {
        return NULL;
    }
    out += top;
    for (size_t i = 0; i < sizeof folders / sizeof *folders; i++) {
        if (!strncmp(out, folders[i][0], strlen(folders[i][0]))) {
            memcpy(out, folders[i][1], strlen(folders[i][1]));
        }
    }
    return out;
}

// The same, but a file that isn't part of the project keeps the name it has in the records
static __attribute__((unused)) const char *file_name(const char *folder, const char *src)
{
    const char *own = game_source(folder, src);
    return own ? own : src;
}

#endif
