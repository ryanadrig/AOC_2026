#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ROWS 512
#define MAX_COLS 512

enum {
    DIR_U = 1 << 0,
    DIR_D = 1 << 1,
    DIR_L = 1 << 2,
    DIR_R = 1 << 3
};

typedef struct {
    char ch;
    unsigned mask;
    int cost;
} TraceSpec;

static const TraceSpec TRACES[] = {
    { '|', DIR_U | DIR_D, 2 },
    { '-', DIR_L | DIR_R, 3 },
    { 'F', DIR_D | DIR_R, 5 },
    { '7', DIR_D | DIR_L, 7 },
    { 'L', DIR_U | DIR_R, 11 },
    { 'J', DIR_U | DIR_L, 13 },
};
static const int NUM_TRACES = (int)(sizeof(TRACES) / sizeof(TRACES[0]));

static const int DR[4] = { -1, 1, 0, 0 };
static const int DC[4] = { 0, 0, -1, 1 };
static const unsigned DIRS[4] = { DIR_U, DIR_D, DIR_L, DIR_R };

static unsigned opp_dir(unsigned d) {
    switch (d) {
        case DIR_U: return DIR_D;
        case DIR_D: return DIR_U;
        case DIR_L: return DIR_R;
        case DIR_R: return DIR_L;
        default:    return 0;
    }
}

static int trace_index(char ch) {
    for (int i = 0; i < NUM_TRACES; i++) {
        if (TRACES[i].ch == ch) return i;
    }
    return -1;
}

/* Returns bitmask of candidate trace indices compatible with current neighbors. */
static unsigned candidate_mask(char grid[MAX_ROWS][MAX_COLS], int rows, int cols, int r, int c) {
    unsigned valid = 0;

    for (int t = 0; t < NUM_TRACES; t++) {
        unsigned tmask = TRACES[t].mask;
        int ok = 1;

        for (int i = 0; i < 4; i++) {
            int nr = r + DR[i];
            int nc = c + DC[i];
            unsigned d = DIRS[i];
            unsigned od = opp_dir(d);
            int wants_conn = (tmask & d) != 0;

            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) {
                if (wants_conn) { ok = 0; break; }
                continue;
            }

            char nch = grid[nr][nc];
            if (nch == '#') {
                if (wants_conn) { ok = 0; break; }
                continue;
            }

            if (nch == '.') {
                /* Damaged neighbor must still have at least one shape supporting od if we connect. */
                if (wants_conn) {
                    int can_support = 0;
                    for (int k = 0; k < NUM_TRACES; k++) {
                        if (TRACES[k].mask & od) {
                            can_support = 1;
                            break;
                        }
                    }
                    if (!can_support) { ok = 0; break; }
                }
            } else {
                int nidx = trace_index(nch);
                if (nidx < 0) { ok = 0; break; }
                int neighbor_connects_back = (TRACES[nidx].mask & od) != 0;
                if (wants_conn != neighbor_connects_back) {
                    ok = 0;
                    break;
                }
            }
        }

        if (ok) {
            valid |= (1u << t);
        }
    }

    return valid;
}

int main(void) {
    char grid[MAX_ROWS][MAX_COLS];
    int rows = 0;
    int cols = 0;

    char line[MAX_COLS + 4];
    while (fgets(line, sizeof(line), stdin)) {
        size_t len = strcspn(line, "\r\n");
        if (len == 0) continue;
        if (rows >= MAX_ROWS || (int)len > MAX_COLS) {
            fprintf(stderr, "Grid exceeds MAX_ROWS/MAX_COLS\n");
            return 1;
        }
        memcpy(grid[rows], line, len);
        grid[rows][len] = '\0';
        if (rows == 0) {
            cols = (int)len;
        } else if ((int)len != cols) {
            fprintf(stderr, "Non-rectangular input at row %d\n", rows);
            return 1;
        }
        rows++;
    }

    /* Fixpoint propagation: deduce any '.' with a unique compatible shape. */
    int changed = 1;
    while (changed) {
        changed = 0;
        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
                if (grid[r][c] != '.') continue;
                unsigned mask = candidate_mask(grid, rows, cols, r, c);
                if (mask != 0 && (mask & (mask - 1)) == 0) {
                    int idx = 0;
                    while (((mask >> idx) & 1u) == 0) idx++;
                    grid[r][c] = TRACES[idx].ch;
                    changed = 1;
                }
            }
        }
    }

    long long total_cost = 0;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            int idx = trace_index(grid[r][c]);
            if (idx >= 0) {
                total_cost += TRACES[idx].cost;
            }
        }
    }

    printf("%lld\n", total_cost);
    return 0;
}
