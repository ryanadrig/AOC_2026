#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#compile n run 
#gcc -O2 -Wall -Wextra day04.c -o day04
#./day04 < input.txt


static int can_fit(const char *s, size_t len, size_t k) {
    char *slots = malloc(k);
    if (!slots) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    memset(slots, '?', k);

    for (size_t i = 0; i < len; i++) {
        char c = s[i];
        if (c == '?') {
            continue;
        }
        size_t idx = i % k;
        if (slots[idx] == '?') {
            slots[idx] = c;
        } else if (slots[idx] != c) {
            free(slots);
            return 0;
        }
    }

    free(slots);
    return 1;
}

static size_t min_instructions(const char *s, size_t len) {
    if (len == 0) {
        return 0;
    }
    for (size_t k = 1; k < len; k++) {
        if (can_fit(s, len, k)) {
            return k;
        }
    }
    return len;
}

int main(void) {
    size_t cap = 4096;
    size_t total_len = 0;
    char *all = malloc(cap);
    if (!all) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    char *line = NULL;
    size_t line_cap = 0;
    ssize_t nread;
    unsigned long long part1 = 0;

    while ((nread = getline(&line, &line_cap, stdin)) != -1) {
        size_t clean_len = 0;
        for (ssize_t i = 0; i < nread; i++) {
            char ch = line[i];
            if (ch == 'r' || ch == 'o' || ch == 'y' ||
                ch == 'g' || ch == 'b' || ch == 'v' || ch == '?') {
                line[clean_len++] = ch;
            }
        }
        line[clean_len] = '\0';

        if (clean_len > 0) {
            part1 += min_instructions(line, clean_len);

            if (total_len + clean_len + 1 > cap) {
                while (total_len + clean_len + 1 > cap) {
                    cap *= 2;
                }
                char *next = realloc(all, cap);
                if (!next) {
                    perror("realloc");
                    free(line);
                    free(all);
                    return EXIT_FAILURE;
                }
                all = next;
            }
            memcpy(all + total_len, line, clean_len);
            total_len += clean_len;
            all[total_len] = '\0';
        }
    }

    unsigned long long part2 = min_instructions(all, total_len);

    printf("Part 1: %llu\n", part1);
    printf("Part 2: %llu\n", part2);

    free(line);
    free(all);
    return 0;
}


