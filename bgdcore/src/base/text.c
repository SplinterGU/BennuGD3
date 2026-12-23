/*
 * libbgdcore - utilidades de texto. Portado de bgdapps/bgdrtm/strings.c de BGD2 (mismos resultados).
 */
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <bgdcore/text.h>
#include <bgdcore/xctype.h>

static char *copy(const char *s) {
    size_t n = strlen(s) + 1;
    char *r = (char *)malloc(n);
    if (r) memcpy(r, s, n);
    return r;
}

char *bgc_text_substr(const char *s, int first, int len) {
    int rlen = (int)strlen(s);
    char *r;

    if (first < 0) {
        first = rlen + first;
        if (first < 0) first = 0;
    } else if (first > rlen - 1) return copy("");

    if (len < 0) {
        len = (rlen - first) + (len + 1);
        if (len < 1) return copy("");
    }
    if (first + len > rlen) len = rlen - first;

    r = (char *)malloc((size_t)len + 1);
    if (!r) return NULL;
    memcpy(r, s + first, (size_t)len);
    r[len] = '\0';
    return r;
}

int64_t bgc_text_find(const char *s, const char *needle, int first) {
    const unsigned char *str1 = (const unsigned char *)s, *str2 = (const unsigned char *)needle;
    const unsigned char *p = str1, *p1, *p2;

    if (first < 0) {
        first += (int)strlen(s);
        if (first < 0) return -1;
        str1 += first;
    } else {
        while (first-- && *str1) str1++;      /* sin strlen */
        if (!*str1) return -1;
    }

    while (*str1) {
        if (*str1 == *str2) {
            p1 = str1 + 1;
            p2 = str2 + 1;
            while (*p1 && *p2 && *p1 == *p2) { p1++; p2++; }
            if (!*p2) return str1 - p;
        }
        str1++;
    }
    return -1;
}

int64_t bgc_text_rfind(const char *s, const char *needle, int first) {
    const unsigned char *str1 = (const unsigned char *)s, *str2 = (const unsigned char *)needle;
    int64_t len_str1 = (int64_t)strlen(s), len_str2 = (int64_t)strlen(needle);
    const unsigned char *p, *p1, *p2;

    if (first < 0) first = -(first + 1);
    else if (first < len_str2) first = (int)(len_str1 - len_str2);
    else first = (int)(len_str1 - first);

    if (!len_str2) return -1;
    if (first > len_str1 - len_str2) first = (int)(len_str1 - len_str2);   /* never past the end */
    if (first < 0) return -1;

    p = str1 + first;
    while (p >= str1) {
        if (*p == *str2) {
            p1 = p + 1;
            p2 = str2 + 1;
            while (*p1 && *p2 && *p1 == *p2) { p1++; p2++; }
            if (!*p2) return p - str1;
        }
        p--;
    }
    return -1;
}

char *bgc_text_upper(const char *s) {
    char *base = (char *)malloc(strlen(s) + 1), *ptr = base;
    if (!base) return NULL;
    for (; *s; ptr++, s++) *ptr = (char)BGC_TOUPPER(*s);
    *ptr = '\0';
    return base;
}

char *bgc_text_lower(const char *s) {
    char *base = (char *)malloc(strlen(s) + 1), *ptr = base;
    if (!base) return NULL;
    for (; *s; ptr++, s++) *ptr = (char)BGC_TOLOWER(*s);
    *ptr = '\0';
    return base;
}

char *bgc_text_strip(const char *s) {
    char *base = copy(s), *ptr = base;
    if (!base) return NULL;
    while (*s == ' ' || *s == '\n' || *s == '\r' || *s == '\t') s++;
    while (*s) *ptr++ = *s++;
    while (ptr > base && (ptr[-1] == ' ' || ptr[-1] == '\n' || ptr[-1] == '\r' || ptr[-1] == '\t')) ptr--;
    *ptr = '\0';
    return base;
}

char *bgc_text_format(double number, int dec, char point, char thousands) {
    char *str, *s, *t, *p;
    int c, neg;
    /* size depends on the number: huge values with thousands separators are long */
    int need = (dec == -1 ? snprintf(NULL, 0, "%f", number) : snprintf(NULL, 0, "%.*f", dec, number)) + 1;

    if (need < 1) return NULL;
    str = (char *)malloc((size_t)need + (size_t)need / 3 + 2);
    if (!str) return NULL;
    s = str;

    if (dec == -1) s += sprintf(str, "%f", number);
    else           s += sprintf(str, "%.*f", dec, number);

    neg = (*str == '-') ? 1 : 0;

    if (dec) {
        p = str;
        while (*p && *p != '.') p++;
        if (*p) *p = point;
    } else {
        p = s;
    }
    /* p = donde esta la coma decimal, s = donde esta el '\0' */

    if (thousands) t = s + (p - (str + neg) - 1) / 3;
    else           t = s;

    c = 0;
    while (s >= str) {
        if (isdigit((unsigned char)*s) && s < p) {
            if (c == 3) {
                *t-- = thousands;
                c = 0;
                continue;
            } else c++;
        }
        *t-- = *s--;
    }
    return str;
}

int bgc_text_casecmp(const char *a, const char *b) {
    const unsigned char *str1 = (const unsigned char *)a, *str2 = (const unsigned char *)b;
    while (*str1 || *str2) {
        if (BGC_TOUPPER(*str1) != BGC_TOUPPER(*str2)) return BGC_TOUPPER(*str1) - BGC_TOUPPER(*str2);
        str1++;
        str2++;
    }
    return 0;
}

char *bgc_text_pad(const char *s, int total, int align) {
    int len = (int)strlen(s), spaces = 0;
    char *str;

    if (len < total) spaces = total - len;
    if (!spaces) return copy(s);

    str = (char *)malloc((size_t)total + 1);
    if (!str) return NULL;
    if (!align) {
        memset(str, ' ', (size_t)spaces);
        strcpy(str + spaces, s);
    } else {
        strcpy(str, s);
        memset(str + len, ' ', (size_t)spaces);
        str[total] = '\0';
    }
    return str;
}

const char *bgc_text_tok(const char *s, const char *delimiters) {
    static char *str = NULL;

    if (s) {
        free(str);
        str = copy(s);
        if (!str) return NULL;
        return strtok(str, delimiters);
    }
    return strtok(NULL, delimiters);
}

/* Code point of the next character, advancing *p. A byte that does not start a valid UTF-8 sequence is taken as ISO-8859-1. */
static uint32_t next_utf8(const unsigned char **p) {
    const unsigned char *s = *p;
    uint32_t c = s[0], min;
    int n, i;

    if (c < 0xC2 || c > 0xF4) { *p = s + 1; return c; }
    if (c < 0xE0)      { n = 1; c &= 0x1F; min = 0x80; }
    else if (c < 0xF0) { n = 2; c &= 0x0F; min = 0x800; }
    else               { n = 3; c &= 0x07; min = 0x10000; }

    for (i = 1; i <= n; i++) {
        if ((s[i] & 0xC0) != 0x80) { *p = s + 1; return s[0]; }
        c = (c << 6) | (s[i] & 0x3F);
    }
    if (c < min) { *p = s + 1; return s[0]; }
    *p = s + n + 1;
    return c;
}

char *bgc_text_utf8_to_latin1(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    char *base = (char *)malloc(strlen(s) + 1), *out = base;
    if (!base) return NULL;
    while (*p) {
        uint32_t c = next_utf8(&p);
        *out++ = c > 0xFF ? '?' : (char)c;
    }
    *out = '\0';
    return base;
}

char *bgc_text_latin1_to_utf8(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    char *base = (char *)malloc(strlen(s) * 2 + 1), *out = base;
    if (!base) return NULL;
    for (; *p; p++) {
        if (*p < 0x80) *out++ = (char)*p;
        else {
            *out++ = (char)(0xC0 | (*p >> 6));
            *out++ = (char)(0x80 | (*p & 0x3F));
        }
    }
    *out = '\0';
    return base;
}

/* --------------------------------------------------------------------------- */
/* utf8_*: the same operations by character. A character is what next_utf8() reads, and they are compared by code point, so
   that a Latin-1 byte and its UTF-8 sequence are the same character. */

typedef struct { uint32_t cp; size_t at; } u8char;

/* The characters of s, followed by one with the position of the end. NULL if there is no memory. */
static u8char *u8_index(const char *s, int64_t *count) {
    u8char *v = (u8char *)malloc((strlen(s) + 1) * sizeof(u8char));
    const unsigned char *p = (const unsigned char *)s;
    int64_t n = 0;
    if (!v) return NULL;
    while (*p) {
        v[n].at = (size_t)((const char *)p - s);
        v[n++].cp = next_utf8(&p);
    }
    v[n].at = (size_t)((const char *)p - s);
    v[n].cp = 0;
    *count = n;
    return v;
}

static size_t u8_put(char *d, uint32_t c) {
    if (c < 0x80) { d[0] = (char)c; return 1; }
    if (c < 0x800) { d[0] = (char)(0xC0 | (c >> 6)); d[1] = (char)(0x80 | (c & 0x3F)); return 2; }
    if (c < 0x10000) {
        d[0] = (char)(0xE0 | (c >> 12)); d[1] = (char)(0x80 | ((c >> 6) & 0x3F)); d[2] = (char)(0x80 | (c & 0x3F));
        return 3;
    }
    d[0] = (char)(0xF0 | (c >> 18)); d[1] = (char)(0x80 | ((c >> 12) & 0x3F));
    d[2] = (char)(0x80 | ((c >> 6) & 0x3F)); d[3] = (char)(0x80 | (c & 0x3F));
    return 4;
}

int bgc_text_has_utf8(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        if (*p < 0xC2) { p++; continue; }
        const unsigned char *start = p;
        next_utf8(&p);
        if (p - start > 1) return 1;
    }
    return 0;
}

int64_t bgc_text_utf8_len(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    int64_t n = 0;
    for (; *p; n++) next_utf8(&p);
    return n;
}

char *bgc_text_utf8_substr(const char *s, int first, int len) {
    int64_t count;
    u8char *v = u8_index(s, &count);
    char *r = NULL;
    if (!v) return NULL;
    int rlen = (int)count;
    if (first < 0) {
        first = rlen + first;
        if (first < 0) first = 0;
    } else if (first > rlen - 1) len = first = 0;
    if (len < 0) {
        len = (rlen - first) + (len + 1);
        if (len < 1) len = 0;
    }
    if (len > rlen - first) len = rlen - first;
    size_t from = v[first].at, bytes = v[first + len].at - from;
    r = (char *)malloc(bytes + 1);
    if (r) {
        memcpy(r, s + from, bytes);
        r[bytes] = '\0';
    }
    free(v);
    return r;
}

static int u8_match(const u8char *s, int64_t n, int64_t at, const u8char *needle, int64_t m) {
    if (!m || at + m > n) return 0;
    for (int64_t i = 0; i < m; i++) if (s[at + i].cp != needle[i].cp) return 0;
    return 1;
}

/* first: as in bgc_text_find / bgc_text_rfind, counted in characters */
static int64_t u8_search(const char *s, const char *needle, int first, int reverse) {
    int64_t n, m, r = -1;
    u8char *a = u8_index(s, &n), *b = u8_index(needle, &m);
    if (a && b) {
        int64_t i;
        if (!reverse) {
            i = first < 0 ? n + first : first;
            if (i >= 0) for (; i < n; i++) if (u8_match(a, n, i, b, m)) { r = i; break; }
        } else {
            if (first < 0) i = -((int64_t)first + 1);
            else if (first < m) i = n - m;
            else i = n - first;
            if (i > n - 1) i = n - 1;
            for (; i >= 0; i--) if (u8_match(a, n, i, b, m)) { r = i; break; }
        }
    }
    free(a);
    free(b);
    return r;
}

int64_t bgc_text_utf8_find(const char *s, const char *needle, int first) { return u8_search(s, needle, first, 0); }
int64_t bgc_text_utf8_rfind(const char *s, const char *needle, int first) { return u8_search(s, needle, first, 1); }

/* Case of the Latin-1 characters; the others stay. Each one keeps its encoding, so the result is never longer. */
static char *u8_case(const char *s, int upper) {
    char *r = (char *)malloc(strlen(s) + 1), *d = r;
    const unsigned char *p = (const unsigned char *)s;
    if (!r) return NULL;
    while (*p) {
        const unsigned char *start = p;
        uint32_t c = next_utf8(&p);
        if (c > 0xFF) { memcpy(d, start, (size_t)(p - start)); d += p - start; continue; }
        unsigned char t = (unsigned char)(upper ? BGC_TOUPPER(c) : BGC_TOLOWER(c));
        if (p - start == 1) *d++ = (char)t;
        else d += u8_put(d, t);
    }
    *d = '\0';
    return r;
}

char *bgc_text_utf8_upper(const char *s) { return u8_case(s, 1); }
char *bgc_text_utf8_lower(const char *s) { return u8_case(s, 0); }

char *bgc_text_utf8_pad(const char *s, int total, int align) {
    int64_t len = bgc_text_utf8_len(s);
    size_t bytes = strlen(s), spaces = len < total ? (size_t)(total - len) : 0;
    if (!spaces) return copy(s);
    char *r = (char *)malloc(bytes + spaces + 1);
    if (!r) return NULL;
    memset(r, ' ', bytes + spaces);
    memcpy(r + (align ? 0 : spaces), s, bytes);
    r[bytes + spaces] = '\0';
    return r;
}

char *bgc_text_utf8_reverse(const char *s) {
    int64_t n;
    u8char *v = u8_index(s, &n);
    if (!v) return NULL;
    char *r = (char *)malloc(v[n].at + 1), *d = r;
    if (r) {
        for (int64_t i = n - 1; i >= 0; i--) {
            size_t bytes = v[i + 1].at - v[i].at;
            memcpy(d, s + v[i].at, bytes);
            d += bytes;
        }
        *d = '\0';
    }
    free(v);
    return r;
}

int64_t bgc_text_utf8_asc(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    return *p ? (int64_t)next_utf8(&p) : 0;
}

char *bgc_text_utf8_chr(int64_t code) {
    char t[5];
    if (code < 0 || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) code = '?';
    t[code ? u8_put(t, (uint32_t)code) : 0] = '\0';
    return copy(t);
}

static int u8_in(uint32_t c, const char *set) {
    const unsigned char *p = (const unsigned char *)set;
    while (*p) if (next_utf8(&p) == c) return 1;
    return 0;
}

const char *bgc_text_utf8_tok(const char *s, const char *delimiters) {
    static char *str = NULL, *next = NULL;

    if (s) {
        free(str);
        next = str = copy(s);
    }
    if (!next) return NULL;

    const unsigned char *p = (const unsigned char *)next, *start;
    for (;;) {                                  /* leading delimiters */
        start = p;
        if (!*p) { next = NULL; return NULL; }
        if (!u8_in(next_utf8(&p), delimiters)) break;
    }
    while (*p) {
        const unsigned char *at = p;
        if (u8_in(next_utf8(&p), delimiters)) {
            *(char *)(uintptr_t)at = '\0';
            next = (char *)(uintptr_t)p;
            return (const char *)start;
        }
    }
    next = NULL;
    return (const char *)start;
}
