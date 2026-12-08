#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long long tri_num(unsigned long long n) {
    return n * (n + 1ULL) / 2ULL;
}

/* Find smallest n >= 1 such that n * (n + 1) / 2 > pos */
static unsigned long long step_for_offset(unsigned long long pos) {
    /* Solve n^2 + n - 2*pos > 0 -> n = floor((-1 + sqrt(1 + 8*pos)) / 2) + 1 */
    long double disc = sqrtl(1.0L + 8.0L * (long double)pos);
    unsigned long long n = (unsigned long long)((-1.0L + disc) / 2.0L);
    while (tri_num(n) <= pos) {
        n++;
    }
    while (n > 1ULL && tri_num(n - 1ULL) > pos) {
        n--;
    }
    return n;
}

/* Return character at 0-based index idx in the infinite extended string */
static char char_at(const char *seed, size_t seed_len, unsigned long long idx) {
    unsigned long long cur = idx;
    while (cur >= (unsigned long long)seed_len) {
        unsigned long long pos = cur - (unsigned long long)seed_len;
        unsigned long long n = step_for_offset(pos);
        unsigned long long prev_tri = tri_num(n - 1ULL);
        unsigned long long offset = pos - prev_tri; /* 0 .. n-1 */
        cur = (2ULL * n - 2ULL) - offset;
    }
    return seed[cur];
}

static char *build_password(const char *seed, size_t seed_len,
                            unsigned long long start_1based,
                            size_t length,
                            unsigned long long extra_offset) {
    char *out = malloc(length + 1);
    if (!out) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    unsigned long long base_0 = (start_1based + extra_offset) - 1ULL;
    for (size_t i = 0; i < length; i++) {
        out[i] = char_at(seed, seed_len, base_0 + (unsigned long long)i);
    }
    out[length] = '\0';
    return out;
}

int main(void) {
    char *buf = NULL;
    size_t cap = 0;
    size_t len = 0;
    int ch;

    while ((ch = getchar()) != EOF) {
        if (len + 1 >= cap) {
            cap = cap ? cap * 2 : 4096;
            char *next = realloc(buf, cap);
            if (!next) {
                perror("realloc");
                free(buf);
                return EXIT_FAILURE;
            }
            buf = next;
        }
        buf[len++] = (char)ch;
    }
    if (!buf) {
        return 0;
    }
    buf[len] = '\0';

    char seed[256] = {0};
    unsigned long long pw_start = 0;
    size_t pw_len = 0;

    /* Parse tokens flexibly across lines/labels such as:
     * Seed: ...
     * Password start: ...
     * Password length: ...
     */
    char *p = buf;
    while (*p != '\0') {
        while (*p != '\0' && !isalnum((unsigned char)*p)) {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        char tok[256];
        size_t tlen = 0;
        while (*p != '\0' && isalnum((unsigned char)*p) && tlen + 1 < sizeof(tok)) {
            tok[tlen++] = *p++;
        }
        tok[tlen] = '\0';

        if (strcmp(tok, "Seed") == 0 || strcmp(tok, "seed") == 0) {
            while (*p != '\0' && !isalpha((unsigned char)*p)) {
                p++;
            }
            size_t slen = 0;
            while (*p != '\0' && isalpha((unsigned char)*p) && slen + 1 < sizeof(seed)) {
                seed[slen++] = *p++;
            }
            seed[slen] = '\0';
        } else if (strcmp(tok, "start") == 0) {
            while (*p != '\0' && !isdigit((unsigned char)*p)) {
                p++;
            }
            pw_start = strtoull(p, &p, 10);
        } else if (strcmp(tok, "length") == 0) {
            while (*p != '\0' && !isdigit((unsigned char)*p)) {
                p++;
            }
            pw_len = (size_t)strtoull(p, &p, 10);
        }
    }

    size_t seed_len = strlen(seed);
    if (seed_len == 0 || pw_start == 0 || pw_len == 0) {
        fprintf(stderr, "Failed to parse Seed, Password start, or Password length.\n");
        free(buf);
        return EXIT_FAILURE;
    }

    char *p1 = build_password(seed, seed_len, pw_start, pw_len, 0ULL);
    char *p2 = build_password(seed, seed_len, pw_start, pw_len, 100000000000000ULL);

    printf("Part 1: %s\n", p1);
    printf("Part 2: %s\n", p2);

    free(p1);
    free(p2);
    free(buf);
    return 0;
}
