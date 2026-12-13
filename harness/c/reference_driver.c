/* The reference's driver: « reference <leaf> [cases [answers]] » reads a file of cases (/cases/cases) and writes a
   file of answers (/answers/answers), one answer per case.
   It holds the ORIGINAL whole (reference/jsmn.h is included as it is, so that its internal functions, which are
   `static`, are reached here) and says, leaf by leaf, what the input is and what the answer is: port/LEAVES.md says
   the same in words. Every leaf is a total function: it refuses no input.

   Framing (the judge's): cases « <u32 length><bytes> »…, answers « <u32 index><u8 status><u32 length><bytes> »…,
   little-endian; status 0 with the answer, or 1, a refusal, with nothing. */

/* The default build of jsmn: no JSMN_STRICT, no JSMN_PARENT_LINKS, no JSMN_STATIC, said here by what is NOT defined,
   and checked: a flag on the command line cannot change what the port is held to. */
#ifdef JSMN_STRICT
#error "the port is held to jsmn's default build: no JSMN_STRICT"
#endif
#ifdef JSMN_PARENT_LINKS
#error "the port is held to jsmn's default build: no JSMN_PARENT_LINKS"
#endif
#ifdef JSMN_STATIC
#error "the port is held to jsmn's default build: no JSMN_STATIC"
#endif
#ifdef JSMN_HEADER
#error "the port is held to jsmn's default build: no JSMN_HEADER"
#endif
#include "../../reference/jsmn.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned char *bytes;
    size_t length, room;
} answer;

static void put(answer *a, const void *bytes, size_t n)
{
    if (n > a->room - a->length)
        exit(4); /* an answer longer than the driver's room: the driver is wrong, never the case */
    memcpy(a->bytes + a->length, bytes, n);
    a->length += n;
}

static void put_byte(answer *a, unsigned byte)
{
    unsigned char b = (unsigned char)byte;
    put(a, &b, 1);
}

static void put_u32(answer *a, unsigned long v)
{
    put_byte(a, v & 255), put_byte(a, (v >> 8) & 255), put_byte(a, (v >> 16) & 255), put_byte(a, (v >> 24) & 255);
}

static void put_i32(answer *a, long v) { put_u32(a, (unsigned long)v & 0xFFFFFFFFUL); }

/* A block of exactly n bytes (one at least), so that a read beyond it is seen by the sanitizer. */
static void *block(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p)
        exit(3);
    return p;
}

/* The tokens: room for `count` of them, all bytes zero before the call (what a caller's calloc gives). */
static jsmntok_t *tokens_of(size_t count)
{
    jsmntok_t *t = block(count * sizeof *t);
    memset(t, 0, count * sizeof *t);
    return t;
}

/* The parser's state and the tokens that exist, as an answer: pos, toknext and toksuper (4 bytes each), then each of
   the first min(toknext, count) tokens as type, start, end and size (4 bytes each); none when `tokens` is NULL. */
static void put_state(answer *out, const jsmn_parser *p, const jsmntok_t *tokens, size_t count)
{
    size_t i, shown = p->toknext < count ? p->toknext : count;
    put_u32(out, p->pos);
    put_u32(out, p->toknext);
    put_i32(out, p->toksuper);
    for (i = 0; tokens && i < shown; i++) {
        put_u32(out, (unsigned long)tokens[i].type);
        put_i32(out, tokens[i].start);
        put_i32(out, tokens[i].end);
        put_i32(out, tokens[i].size);
    }
}

/* « primitive »: byte a, byte b, then the JSON text js. The parser is at pos = a % (len + 1), with toknext =
   (b >> 3) % 4 and toksuper -1; the tokens are b % 4 in number, and NULL when bit 2 of b is set. The answer: the return
   value of jsmn_parse_primitive (4 bytes), then the state. « string » is the same with jsmn_parse_string. */
static void leaf_cursor(const unsigned char *in, size_t n, answer *out, int string)
{
    unsigned a = n > 0 ? in[0] : 0, b = n > 1 ? in[1] : 0;
    const unsigned char *rest = in + (n > 2 ? 2 : n);
    size_t len = n > 2 ? n - 2 : 0, count = b % 4;
    char *js = block(len);
    jsmntok_t *tokens = tokens_of(count);
    jsmn_parser parser;
    int r;
    if (len)
        memcpy(js, rest, len);
    jsmn_init(&parser);
    parser.pos = a % (len + 1);
    parser.toknext = (b >> 3) % 4;
    r = string ? jsmn_parse_string(&parser, js, len, (b >> 2) & 1 ? NULL : tokens, count)
               : jsmn_parse_primitive(&parser, js, len, (b >> 2) & 1 ? NULL : tokens, count);
    put_i32(out, r);
    put_state(out, &parser, (b >> 2) & 1 ? NULL : tokens, count);
    free(js);
    free(tokens);
}

static void leaf_primitive(const unsigned char *in, size_t n, answer *out) { leaf_cursor(in, n, out, 0); }
static void leaf_string(const unsigned char *in, size_t n, answer *out) { leaf_cursor(in, n, out, 1); }

/* « parse »: byte b, then the JSON text js. A fresh parser, b & 31 tokens, NULL when bit 5 of b is set. The answer: the
   return value of jsmn_parse (4 bytes), then the state. */
static void leaf_parse(const unsigned char *in, size_t n, answer *out)
{
    unsigned b = n > 0 ? in[0] : 0;
    size_t len = n > 1 ? n - 1 : 0, count = b & 31;
    char *js = block(len);
    jsmntok_t *tokens = tokens_of(count);
    jsmn_parser parser;
    int r;
    if (len)
        memcpy(js, in + 1, len);
    jsmn_init(&parser);
    r = jsmn_parse(&parser, js, len, (b >> 5) & 1 ? NULL : tokens, (unsigned)count);
    put_i32(out, r);
    put_state(out, &parser, (b >> 5) & 1 ? NULL : tokens, count);
    free(js);
    free(tokens);
}

/* « resume »: byte b (as « parse »), byte c, then the JSON text js. The parser is called a first time on the first
   c % (len + 1) bytes of the text, then a second time, the same parser and tokens, on all of it. The answer: the first
   return value, the second (4 bytes each), then the state. */
static void leaf_resume(const unsigned char *in, size_t n, answer *out)
{
    unsigned b = n > 0 ? in[0] : 0, c = n > 1 ? in[1] : 0;
    size_t len = n > 2 ? n - 2 : 0, count = b & 31;
    size_t first = c % (len + 1);
    char *js = block(len);
    jsmntok_t *tokens = tokens_of(count);
    jsmntok_t *used = (b >> 5) & 1 ? NULL : tokens;
    jsmn_parser parser;
    int r1, r2;
    if (len)
        memcpy(js, in + 2, len);
    jsmn_init(&parser);
    r1 = jsmn_parse(&parser, js, first, used, (unsigned)count);
    r2 = jsmn_parse(&parser, js, len, used, (unsigned)count);
    put_i32(out, r1);
    put_i32(out, r2);
    put_state(out, &parser, used, count);
    free(js);
    free(tokens);
}

typedef void (*leaf_function)(const unsigned char *in, size_t n, answer *out);

static int write_u32(FILE *f, unsigned long v)
{
    unsigned char b[4];
    b[0] = v & 255, b[1] = (v >> 8) & 255, b[2] = (v >> 16) & 255, b[3] = (v >> 24) & 255;
    return fwrite(b, 1, 4, f) == 4;
}

int main(int argc, char **argv)
{
    static const struct { const char *name; leaf_function leaf; } leaves[] = {
        {"primitive", leaf_primitive}, {"string", leaf_string}, {"parse", leaf_parse}, {"resume", leaf_resume}};
    leaf_function leaf = NULL;
    FILE *in, *out;
    unsigned char *cases;
    long size;
    size_t at = 0, i;
    unsigned long index = 0;
    for (i = 0; argc >= 2 && argc <= 4 && i < sizeof leaves / sizeof *leaves; i++)
        if (!strcmp(argv[1], leaves[i].name))
            leaf = leaves[i].leaf;
    if (!leaf)
        return 2;
    in = fopen(argc > 2 ? argv[2] : "/cases/cases", "rb");
    if (!in || fseek(in, 0, SEEK_END) || (size = ftell(in)) < 0 || fseek(in, 0, SEEK_SET))
        return 3;
    cases = malloc((size_t)size + 1);
    if (!cases || fread(cases, 1, (size_t)size, in) != (size_t)size)
        return 3;
    fclose(in);
    out = fopen(argc > 3 ? argv[3] : "/answers/answers", "wb");
    if (!out)
        return 3;
    while (at + 4 <= (size_t)size) {
        unsigned long n = (unsigned long)cases[at] | (unsigned long)cases[at + 1] << 8 |
                          (unsigned long)cases[at + 2] << 16 | (unsigned long)cases[at + 3] << 24;
        unsigned char *given;
        answer a;
        at += 4;
        if (n > (size_t)size - at)
            return 3;
        given = malloc(n ? n : 1);
        a.room = 64 * (size_t)n + 64;
        a.length = 0;
        a.bytes = malloc(a.room);
        if (!given || !a.bytes)
            return 3;
        memcpy(given, cases + at, n);
        leaf(given, n, &a);
        if (!write_u32(out, index++) || fputc(0, out) == EOF || !write_u32(out, a.length) ||
            fwrite(a.bytes, 1, a.length, out) != a.length)
            return 3;
        free(given);
        free(a.bytes);
        at += n;
    }
    free(cases);
    return (at == (size_t)size && fclose(out) == 0) ? 0 : 3;
}
