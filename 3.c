
#######Complexity & NotesTime Complexity: Part 1 runs in $O(R \cdot C \cdot \min(R, C))$, and Part 2 runs in $O(R^2 \cdot C^2)$ in the worst case—fast enough for typical Advent of Code grid sizes in C, though collecting tree coordinates into a compact (r, c) list first can speed up sparse grids by skipping empty . cells early.Integer Overflow: Using long long for square counts avoids overflow on dense inputs with many squares.



#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *cells;
    int rows;
    int cols;
} Grid;

static bool is_tree(const Grid *g, int r, int c) {
    if (r < 0 || r >= g->rows || c < 0 || c >= g->cols) {
        return false;
    }
    return g->cells[(size_t)r * (size_t)g->cols + (size_t)c] == '#';
}

static bool strictly_after(int r, int c, int base_r, int base_c) {
    return (r > base_r) || (r == base_r && c > base_c);
}

static long long solve_part1(const Grid *g) {
    long long count = 0;
    int max_d = (g->rows < g->cols ? g->rows : g->cols) - 1;

    for (int r = 0; r < g->rows; r++) {
        for (int c = 0; c < g->cols; c++) {
            if (!is_tree(g, r, c)) {
                continue;
            }
            for (int d = 1; d <= max_d; d++) {
                if (is_tree(g, r + d, c) &&
                    is_tree(g, r, c + d) &&
                    is_tree(g, r + d, c + d)) {
                    count++;
                }
            }
        }
    }
    return count;
}

static long long solve_part2(const Grid *g) {
    long long count = 0;

    for (int r = 0; r < g->rows; r++) {
        for (int c = 0; c < g->cols; c++) {
            if (!is_tree(g, r, c)) {
                continue;
            }

            /* P = (r, c) is the lexicographically smallest corner of the square.
             * Any adjacent corner Q = (r + dr, c + dc) must be strictly after P. */
            for (int dr = 0; dr < g->rows; dr++) {
                for (int dc = -g->cols; dc < g->cols; dc++) {
                    if (dr == 0 && dc <= 0) {
                        continue;
                    }

                    int qr = r + dr;
                    int qc = c + dc;
                    if (!strictly_after(qr, qc, r, c) || !is_tree(g, qr, qc)) {
                        continue;
                    }

                    /* 90-degree rotation of (dr, dc) -> (-dc, dr) */
                    int v1r = -dc;
                    int v1c = dr;

                    int rr = r + v1r;
                    int rc = c + v1c;
                    int sr = r + dr + v1r;
                    int sc = c + dc + v1c;

                    if (strictly_after(rr, rc, r, c) &&
                        strictly_after(sr, sc, r, c) &&
                        is_tree(g, rr, rc) &&
                        is_tree(g, sr, sc)) {
                        count++;
                    }
                }
            }
        }
    }
    return count;
}

static Grid read_grid(FILE *fp) {
    Grid g = {NULL, 0, 0};
    size_t cap = 4096;
    size_t len = 0;
    char *buf = malloc(cap);
    if (!buf) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }

    char line[4096];
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) {
            line[--n] = '\0';
        }
        if (n == 0) {
            continue;
        }
        if (g.cols == 0) {
            g.cols = (int)n;
        }
        if (len + n > cap) {
            while (len + n > cap) {
                cap *= 2;
            }
            char *next = realloc(buf, cap);
            if (!next) {
                free(buf);
                perror("realloc");
                exit(EXIT_FAILURE);
            }
            buf = next;
        }
        memcpy(buf + len, line, n);
        len += n;
        g.rows++;
    }

    g.cells = buf;
    return g;
}

int main(void) {
    Grid g = read_grid(stdin);
    printf("Part 1: %lld\n", solve_part1(&g));
    printf("Part 2: %lld\n", solve_part2(&g));
    free(g.cells);
    return 0;
}
