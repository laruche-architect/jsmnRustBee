/* The generator of cases: « generate <leaf> <count> [cases] », the seed (hexadecimal) on its input; writes /cases/cases
   (the judge's framing: « <u32 length><bytes> »…). For each leaf:
   - FIXED cases, at every draw: the empty input, every byte jsmn compares with (the quote, the backslash, the six
     escapes, the hexadecimal digits at their edges, the delimiters, the controls and the bytes 127 and above, the zero
     byte), texts cut short at every kind of place, and the quirks a port is likely to miss (a primitive at the very end
     of the text, a closing bracket that matches nothing, tokens too few by one, a parse resumed after a partial text);
   - DRAWN cases, from what a JSON text is made of: objects and arrays nested, strings with every escape good and bad,
     numbers and words, delimiters of every kind, then damaged: a byte taken out, a byte of the structure put in, the
     text cut short, a zero byte or a control byte, and the count of tokens around what the text needs.
   A wrong leaf that is accepted names a path these cases do not reach: add the case here. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LONGEST = 1024 }; /* the manifest's largest « case_bytes » */

static unsigned long long state[2];

static unsigned long long next(void)
{
    unsigned long long a = state[0], b = state[1];
    state[0] = b;
    a ^= a << 23;
    state[1] = a ^ b ^ (a >> 17) ^ (b >> 26);
    return state[1] + b;
}

static size_t below(size_t n) { return (size_t)(next() % n); }

typedef struct {
    unsigned char bytes[LONGEST];
    size_t length, most;
} text;

static void put(text *t, int byte)
{
    if (t->length < t->most)
        t->bytes[t->length++] = (unsigned char)byte;
}

static void puts_in(text *t, const char *s)
{
    while (*s)
        put(t, *s++);
}

static const char hex_digits[] = "0123456789abcdefABCDEF";

/* Bytes that are not text: controls, 127 and above, the zero byte. */
static int odd_byte(void)
{
    switch (below(6)) {
    case 0: return 0;
    case 1: return 1 + (int)below(31);
    case 2: return 127;
    case 3: return 128 + (int)below(128);
    case 4: return 255;
    default: return 31;
    }
}

static void json_value(text *t, int depth);

static void json_string(text *t)
{
    size_t n = below(8);
    put(t, '"');
    while (n--) {
        switch (below(12)) {
        case 0: /* a good escape */
            put(t, '\\');
            put(t, "\"/\\bfrnt"[below(8)]);
            break;
        case 1: /* \u and its four digits, good or not */
        case 2: {
            size_t k, digits = below(6);
            put(t, '\\'), put(t, 'u');
            for (k = 0; k < digits; k++)
                put(t, below(8) ? hex_digits[below(22)] : "gG/:@`xz \""[below(10)]);
            break;
        }
        case 3: /* a bad escape, or a lone backslash */
            put(t, '\\');
            if (below(2))
                put(t, "aAxX0 'qvw"[below(10)]);
            break;
        case 4:
            put(t, odd_byte());
            break;
        case 5:
            put(t, "{}[],: \t\n\r"[below(10)]);
            break;
        default:
            put(t, 'a' + (int)below(26));
        }
    }
    if (below(10))
        put(t, '"');
}

static void json_primitive(text *t)
{
    static const char *const words[] = {"true", "false", "null", "0", "-1", "12", "3.5", "-0.25e+10", "1E5", "tru", "nul",
                                         "fals", "abc", "+1", ".5", "0x1F", "NaN", "1e", "--1", "a:b", "x.y"};
    puts_in(t, words[below(sizeof words / sizeof *words)]);
    if (!below(8))
        put(t, odd_byte());
}

static void json_value(text *t, int depth)
{
    size_t k, n;
    int kind = (int)below(depth > 3 ? 2 : 4);
    switch (kind) {
    case 0:
        json_string(t);
        break;
    case 1:
        json_primitive(t);
        break;
    case 2: /* an object */
        put(t, '{');
        for (n = below(4), k = 0; k < n; k++) {
            if (k)
                put(t, ',');
            json_string(t);
            if (below(12))
                put(t, ':');
            if (below(8))
                json_value(t, depth + 1);
        }
        if (below(12))
            put(t, '}');
        break;
    default: /* an array */
        put(t, '[');
        for (n = below(4), k = 0; k < n; k++) {
            if (k)
                put(t, below(10) ? ',' : ' ');
            json_value(t, depth + 1);
        }
        if (below(12))
            put(t, ']');
    }
}

static void json_blank(text *t)
{
    size_t n = below(3);
    while (n--)
        put(t, " \t\r\n"[below(4)]);
}

/* A JSON text, whole or damaged. */
static void json_text(text *t)
{
    size_t k, n = 1 + below(3);
    for (k = 0; k < n; k++) {
        json_blank(t);
        json_value(t, 0);
        json_blank(t);
    }
    if (below(3) == 0 && t->length) { /* damaged */
        size_t at = below(t->length), kind = below(5);
        if (kind == 0) { /* one byte out */
            memmove(t->bytes + at, t->bytes + at + 1, t->length - at - 1);
            t->length--;
        } else if (kind == 1 && t->length < t->most) { /* one byte of the structure in */
            memmove(t->bytes + at + 1, t->bytes + at, t->length - at);
            t->bytes[at] = (unsigned char)"{}[]\",:\\ "[below(9)];
            t->length++;
        } else if (kind == 2) { /* cut short */
            t->length = at;
        } else if (kind == 3) { /* one byte replaced by a byte that is not text */
            t->bytes[at] = (unsigned char)odd_byte();
        } else { /* the end replaced by a zero byte and more */
            t->bytes[at] = 0;
        }
    }
}

/* About how many tokens a text needs: the count a parse is given is drawn around it. */
static unsigned tokens_about(const text *t, size_t from)
{
    size_t i;
    unsigned n = 1;
    for (i = from; i < t->length; i++)
        if (t->bytes[i] == '{' || t->bytes[i] == '[' || t->bytes[i] == '"' || t->bytes[i] == ',')
            n++;
    return n;
}

static unsigned parse_selector(const text *t, size_t from)
{
    unsigned count;
    switch (below(8)) {
    case 0: count = 0; break;
    case 1: count = 31; break;
    case 2: count = (unsigned)below(32); break;
    default: count = tokens_about(t, from) + (unsigned)below(3) - 1; /* too few by one, exact, one over */
    }
    return (count & 31u) | (below(8) == 0 ? 32u : 0u);
}

/* « primitive » and « string »: byte a, byte b, then a text. The position a is a place a leaf is likely to be called at. */
static void drawn_cursor(text *t, int string)
{
    text body;
    size_t k, n = 1 + below(3), at = 0;
    body.length = 0, body.most = t->most - 2;
    for (k = 0; k < n; k++) {
        if (k && below(2))
            put(&body, ' ');
        if (k == 0 || below(2))
            at = body.length;
        if (string)
            json_string(&body);
        else
            json_primitive(&body);
        if (below(3))
            put(&body, ",]} \t:\r\n"[below(8)]);
    }
    put(t, below(5) ? (int)at : (int)below(256));
    put(t, (int)below(256));
    for (k = 0; k < body.length; k++)
        put(t, body.bytes[k]);
}

static void drawn_primitive(text *t) { drawn_cursor(t, 0); }
static void drawn_string(text *t) { drawn_cursor(t, 1); }

static void drawn_parse(text *t)
{
    text body;
    size_t k;
    body.length = 0, body.most = t->most - 1;
    json_text(&body);
    put(t, (int)parse_selector(&body, 0));
    for (k = 0; k < body.length; k++)
        put(t, body.bytes[k]);
}

static void drawn_resume(text *t)
{
    text body;
    size_t k;
    body.length = 0, body.most = t->most - 2;
    json_text(&body);
    put(t, (int)parse_selector(&body, 0));
    put(t, below(4) ? (int)below(body.length + 1) : (int)below(256)); /* where the first call stops */
    for (k = 0; k < body.length; k++)
        put(t, body.bytes[k]);
}

static FILE *out;

static void emit(const unsigned char *bytes, size_t n)
{
    unsigned char head[4];
    head[0] = n & 255, head[1] = (n >> 8) & 255, head[2] = (n >> 16) & 255, head[3] = (n >> 24) & 255;
    if (fwrite(head, 1, 4, out) != 4 || fwrite(bytes, 1, n, out) != n)
        exit(3);
}

/* A fixed case: its first bytes, then a text (that may hold a zero byte: it is given with its length). */
static int fixed(const unsigned char *prefix, size_t prefix_length, const char *body, size_t body_length, size_t most,
                 size_t left)
{
    unsigned char bytes[LONGEST];
    size_t n = 0, i;
    if (!left)
        return 0;
    for (i = 0; i < prefix_length && n < most; i++)
        bytes[n++] = prefix[i];
    for (i = 0; i < body_length && n < most; i++)
        bytes[n++] = (unsigned char)body[i];
    emit(bytes, n);
    return 1;
}

/* Texts of the strings, the primitives and the whole JSON the original is called on. Written with explicit lengths,
   because some hold a zero byte. */
typedef struct {
    const char *text;
    size_t length;
} edge;

#define E(s) {s, sizeof s - 1}
static const edge strings[] = {
    E(""), E("\""), E("\"\""), E("\"abc\""), E("\"abc"), E("\"a\\\"b\""), E("\"a\\\\\""), E("\"a\\/b\\b\\f\\r\\n\\t\""),
    E("\"\\"), E("\"\\\""), E("\"\\x\""), E("\"\\a\""), E("\"\\u\""), E("\"\\u1\""), E("\"\\u12\""), E("\"\\u123\""),
    E("\"\\u1234\""), E("\"\\u1234"), E("\"\\u12345\""), E("\"\\uabcdef\""), E("\"\\uABCDEF\""), E("\"\\u00g0\""),
    E("\"\\u00G0\""), E("\"\\u00/0\""), E("\"\\u00:0\""), E("\"\\u00@0\""), E("\"\\u00`0\""), E("\"\\u00 0\""),
    E("\"\\u\"\""), E("\"a\0b\""), E("\"\0\""), E("\"a\\\0b\""), E("\"\\u12\0 4\""), E("\"\x01\x1f\x7f\x80\xff\""),
    E("xyz\"abc\""), E(" \"a\" \"b\""), E("\"a\",\"b\""), E("\"\\\\\\\""), E("\"\\\\\\\\\""), E("\"\\u0041\\u0042\"")};
static const edge primitives[] = {
    E(""), E("t"), E("true"), E("false"), E("null"), E("tru"), E("0"), E("-1"), E("12"), E("1.5e-3"), E("1 2"), E("1\t2"),
    E("1\r2"), E("1\n2"), E("1,2"), E("1]"), E("1}"), E("1:2"), E("a:b"), E("1\"2"), E("1[2"), E("1{2"), E("\x01"), E("1\x01"),
    E("1\x1f"), E("1 \x1f"), E("1\x7f"), E("1\x80"), E("1\xff"), E("\xc3\xa9"), E("1\0" "2"), E("\0" "1"), E(" "), E(","),
    E("]"), E(":"), E("abc"), E("abc "), E("abc,def"), E("~"), E("1~"), E("12345678901234567890")};
static const edge texts[] = {
    E(""), E(" "), E("{}"), E("[]"), E("{"), E("["), E("}"), E("]"), E("{]"), E("[}"), E("{}}"), E("[]]"), E("][" ), E("}{"),
    E("{\"a\":1}"), E("{\"a\":1,\"b\":2}"), E("{\"a\":[1,2,{\"b\":null}]}"), E("[1,2,3]"), E("[1 2 3]"), E("[1,2"), E("[1,"),
    E("[,]"), E("[1,]"), E("{,}"), E("{\"a\"}"), E("{\"a\""), E("{\"a\":"), E("{\"a\":1,}"), E("{\"a\" \"b\"}"),
    E("{\"a\":\"b\",\"c\":\"d\"}"), E("[\"a\":\"b\"]"), E("{1:2}"), E("{a:1}"), E("{\"a\":{\"b\":{\"c\":1}}}"), E("[[[[]]]]"),
    E("[[[["), E("]]]]"), E("\"just a string\""), E("\"unfinished"), E("42"), E("-4.2e1"), E("true"), E("tru"),
    E("[true,false,null]"), E("{\"a\":tru"), E("{\"a\":tru}"), E("{\"a\":1}{\"b\":2}"), E("[1][2]"), E("1 2"), E(":"), E(","),
    E("{\"a\"::1}"), E("{\"a\":1:2}"), E("[\"a\",\"b\",\"c\"]"), E("[\"\\u0041\"]"), E("[\"\\uZZZZ\"]"), E("[\"\\q\"]"),
    E("{\"a\":\"b\\\"c\"}"), E("{\"a\":1\0,\"b\":2}"), E("{\"a\":\0}"), E("\0{}"), E("{}\0{}"), E("[\"a\0b\"]"),
    E("\t{\r\n\"a\"\t:\t1\n}\r"), E("[1\x01]"), E("[\x01]"), E("{\"a\":\x7f}"), E("[\xc3\xa9]"), E("[1,2,3,4,5,6,7,8,9]"),
    E("{\"a\":[],\"b\":{}}"), E("[{},[],{},[]]"), E("{\"a\":[{\"b\":[{\"c\":[]}]}]}")};
#undef E

int main(int argc, char **argv)
{
    static const struct {
        const char *name;
        void (*drawn)(text *);
        size_t most; /* the leaf's « case_bytes » */
    } leaves[] = {{"primitive", drawn_primitive, 256}, {"string", drawn_string, 256}, {"parse", drawn_parse, 512},
                  {"resume", drawn_resume, 512}};
    char hex[65] = {0};
    unsigned long count, made = 0;
    size_t which = sizeof leaves / sizeof *leaves, i, k, n;

    if (argc < 3 || argc > 4)
        return 2;
    for (i = 0; i < sizeof leaves / sizeof *leaves; i++)
        if (!strcmp(argv[1], leaves[i].name))
            which = i;
    if (which == sizeof leaves / sizeof *leaves)
        return 2;
    count = strtoul(argv[2], NULL, 10);
    if (!count || scanf("%64[0-9a-f]", hex) != 1 || strlen(hex) != 64)
        return 2;
    for (i = 0; i < 4; i++) { /* the whole seed, folded into the state */
        char part[17] = {0};
        memcpy(part, hex + 16 * i, 16);
        state[i & 1] ^= strtoull(part, NULL, 16) + 0x9E3779B97F4A7C15ULL * (i + 1);
    }
    if (!state[0] && !state[1])
        state[0] = 1;
    for (i = 0; i < 20; i++)
        next();
    out = fopen(argc > 3 ? argv[3] : "/cases/cases", "wb");
    if (!out)
        return 3;

    /* The fixed cases. */
    {
        size_t most = leaves[which].most;
        const char *name = argv[1];
        emit((const unsigned char *)"", 0), made++;
        if (!strcmp(name, "primitive") || !strcmp(name, "string")) {
            const edge *list = strcmp(name, "string") ? primitives : strings;
            size_t listed = strcmp(name, "string") ? sizeof primitives / sizeof *primitives : sizeof strings / sizeof *strings;
            /* b: the tokens' number (0 to 3), NULL tokens (bit 2), the tokens already taken (bits 3 and 4) */
            static const unsigned char bs[] = {0, 1, 2, 3, 4, 5, 8, 9, 11, 17, 18, 27, 31};
            for (i = 0; i < listed; i++)
                for (k = 0; k < sizeof bs; k++) {
                    unsigned char prefix[2];
                    size_t length = list[i].length, places[3];
                    places[0] = 0, places[1] = length / 2, places[2] = length;
                    for (n = 0; n < 3; n++) {
                        prefix[0] = (unsigned char)places[n], prefix[1] = bs[k];
                        made += (unsigned long)fixed(prefix, 2, list[i].text, length, most, count - made);
                    }
                }
        } else {
            int resume = !strcmp(name, "resume");
            static const unsigned char bs_parse[] = {0, 1, 2, 3, 5, 31, 32, 33, 35, 63}, bs_resume[] = {0, 3, 31, 32, 35};
            const unsigned char *bs = resume ? bs_resume : bs_parse;
            size_t kinds = resume ? sizeof bs_resume : sizeof bs_parse;
            for (i = 0; i < sizeof texts / sizeof *texts; i++)
                for (k = 0; k < kinds; k++) {
                    size_t length = texts[i].length, places[4];
                    unsigned char prefix[2];
                    if (!resume) {
                        prefix[0] = bs[k];
                        made += (unsigned long)fixed(prefix, 1, texts[i].text, length, most, count - made);
                        continue;
                    }
                    places[0] = 0, places[1] = length / 2, places[2] = length, places[3] = length ? length - 1 : 0;
                    for (n = 0; n < 4; n++) {
                        prefix[0] = bs[k], prefix[1] = (unsigned char)places[n];
                        made += (unsigned long)fixed(prefix, 2, texts[i].text, length, most, count - made);
                    }
                }
        }
    }

    /* The drawn cases. */
    for (; made < count; made++) {
        text t;
        t.length = 0, t.most = leaves[which].most;
        leaves[which].drawn(&t);
        emit(t.bytes, t.length);
    }
    return fclose(out) == 0 ? 0 : 3;
}
