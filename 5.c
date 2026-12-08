#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BUTTONS 256
#define MAX_VAL_PART2 9999
#define STATE_SPACE 10000

typedef enum {
    BTN_APPEND,
    BTN_MUL,
    BTN_DIV,
    BTN_REPLACE,
    BTN_OCT,
    BTN_BKSP
} ButtonKind;

typedef struct {
    ButtonKind kind;
    long long arg1;
    long long arg2;
} Button;

static long long append_digits(long long v, long long a) {
    if (v == 0) {
        return a;
    }
    long long scale = 1;
    long long tmp = a;
    if (tmp == 0) {
        scale = 10;
    } else {
        while (tmp > 0) {
            scale *= 10;
            tmp /= 10;
        }
    }
    return v * scale + a;
}

static long long replace_digit(long long v, long long from_d, long long to_d) {
    char buf[64];
    int n = snprintf(buf, sizeof(buf), "%lld", v);
    for (int i = 0; i < n; i++) {
        if (buf[i] - '0' == from_d) {
            buf[i] = (char)('0' + to_d);
        }
    }
    return strtoll(buf, NULL, 10);
}

static long long to_oct_decimal(long long v) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%llo", (unsigned long long)v);
    return strtoll(buf, NULL, 10);
}

static long long apply_button(long long v, const Button *b) {
    switch (b->kind) {
        case BTN_APPEND:
            return append_digits(v, b->arg1);
        case BTN_MUL:
            return v * b->arg1;
        case BTN_DIV:
            return b->arg1 != 0 ? (v / b->arg1) : v;
        case BTN_REPLACE:
            return replace_digit(v, b->arg1, b->arg2);
        case BTN_OCT:
            return to_oct_decimal(v);
        case BTN_BKSP:
            return v / 10;
    }
    return v;
}

static int parse_buttons(const char *src, Button *out, int max_btns) {
    int count = 0;
    const char *p = src;

    while (*p != '\0' && count < max_btns) {
        if (*p != '[') {
            p++;
            continue;
        }
        const char *end = strchr(p + 1, ']');
        if (!end) {
            break;
        }

        size_t len = (size_t)(end - (p + 1));
        char tok[64];
        if (len >= sizeof(tok)) {
            len = sizeof(tok) - 1;
        }
        memcpy(tok, p + 1, len);
        tok[len] = '\0';

        if (strcmp(tok, "bksp") == 0) {
            out[count++] = (Button){BTN_BKSP, 0, 0};
        } else if (strcmp(tok, "oct") == 0) {
            out[count++] = (Button){BTN_OCT, 0, 0};
        } else if (tok[0] == '*') {
            out[count++] = (Button){BTN_MUL, strtoll(tok + 1, NULL, 10), 0};
        } else if (tok[0] == '/') {
            out[count++] = (Button){BTN_DIV, strtoll(tok + 1, NULL, 10), 0};
        } else if (strstr(tok, "->") != NULL) {
            char *arrow = strstr(tok, "->");
            *arrow = '\0';
            long long a = strtoll(tok, NULL, 10);
            long long b = strtoll(arrow + 2, NULL, 10);
            out[count++] = (Button){BTN_REPLACE, a, b};
        } else {
            out[count++] = (Button){BTN_APPEND, strtoll(tok, NULL, 10), 0};
        }

        p = end + 1;
    }

    return count;
}

static int cmp_ll(const void *a, const void *b) {
    long long va = *(const long long *)a;
    long long vb = *(const long long *)b;
    if (va < vb) return -1;
    if (va > vb) return 1;
    return 0;
}

static unsigned long long solve_part1(const Button *btns, int n_btns) {
    size_t cap = 4096;
    size_t count = 0;
    long long *vals = malloc(cap * sizeof(long long));
    if (!vals) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    vals[count++] = 0;

    size_t level_start = 0;
    size_t level_end = count;

    for (int depth = 0; depth < 3; depth++) {
        for (size_t idx = level_start; idx < level_end; idx++) {
            long long cur = vals[idx];
            for (int b = 0; b < n_btns; b++) {
                long long nxt = apply_button(cur, &btns[b]);
                if (nxt < 0) {
                    continue;
                }
                if (count == cap) {
                    cap *= 2;
                    long long *tmp = realloc(vals, cap * sizeof(long long));
                    if (!tmp) {
                        perror("realloc");
                        free(vals);
                        exit(EXIT_FAILURE);
                    }
                    vals = tmp;
                }
                vals[count++] = nxt;
            }
        }
        level_start = level_end;
        level_end = count;
    }

    qsort(vals, count, sizeof(long long), cmp_ll);

    unsigned long long sum = 0;
    for (size_t i = 0; i < count; i++) {
        if (i == 0 || vals[i] != vals[i - 1]) {
            sum += (unsigned long long)vals[i];
        }
    }

    free(vals);
    return sum;
}

static unsigned long long solve_part2(const Button *btns, int n_btns) {
    unsigned char seen[STATE_SPACE] = {0};
    int queue[STATE_SPACE];
    int head = 0;
    int tail = 0;

    seen[0] = 1;
    queue[tail++] = 0;
    unsigned long long sum = 0;

    while (head < tail) {
        int cur = queue[head++];
        sum += (unsigned long long)cur;

        for (int b = 0; b < n_btns; b++) {
            long long nxt = apply_button((long long)cur, &btns[b]);
            if (nxt < 0 || nxt > MAX_VAL_PART2) {
                continue;
            }
            int w = (int)nxt;
            if (!seen[w]) {
                seen[w] = 1;
                queue[tail++] = w;
            }
        }
    }

    return sum;
}

int main(void) {
    size_t cap = 4096;
    size_t len = 0;
    char *buf = malloc(cap);
    if (!buf) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    int ch;
    while ((ch = getchar()) != EOF) {
        if (len + 1 >= cap) {
            cap *= 2;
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
    buf[len] = '\0';

    Button btns[MAX_BUTTONS];
    int n_btns = parse_buttons(buf, btns, MAX_BUTTONS);

    printf("Part 1: %llu\n", solve_part1(btns, n_btns));
    printf("Part 2: %llu\n", solve_part2(btns, n_btns));

    free(buf);
    return 0;
}
