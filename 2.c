#include <stdio.h>

static int color_index(char c) {
    switch (c) {
        case 'r': return 0;
        case 'o': return 1;
        case 'y': return 2;
        case 'g': return 3;
        case 'b': return 4;
        case 'v': return 5;
        default:  return -1;
    }
}

static long long step_distance(int from, int to) {
    int d = (to - from + 6) % 6;
    return (d == 0) ? 6LL : (long long)d;
}

int main(void) {
    long long part1 = 0;
    long long counts[6] = {0};
    int pos = 0; /* Starts at 'r' */
    int ch;

    while ((ch = getchar()) != EOF) {
        int idx = color_index((char)ch);
        if (idx < 0) {
            continue;
        }
        part1 += step_distance(pos, idx);
        pos = idx;
        counts[idx]++;
    }

    /* Part 2: greedily pick whichever remaining color maximizes distance from pos */
    long long part2 = 0;
    pos = 0;
    for (;;) {
        int best_color = -1;
        long long best_dist = -1;

        for (int c = 0; c < 6; c++) {
            if (counts[c] > 0) {
                long long d = step_distance(pos, c);
                if (d > best_dist) {
                    best_dist = d;
                    best_color = c;
                }
            }
        }

        if (best_color < 0) {
            break;
        }

        part2 += best_dist;
        pos = best_color;
        counts[best_color]--;
    }

    printf("Part 1: %lld\n", part1);
    printf("Part 2: %lld\n", part2);
    return 0;
}
