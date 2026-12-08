#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LOCS 4096
#define MAX_EQS  8192
#define NAME_LEN 64

typedef enum {
    RULE_AT,
    RULE_FROM,
    RULE_BETWEEN
} RuleKind;

typedef struct {
    RuleKind kind;
    int a;
    int b;
    int c;
    long long dx;
    long long dy;
} Rule;

static char loc_names[MAX_LOCS][NAME_LEN];
static int num_locs = 0;

static Rule rules[MAX_EQS];
static int num_rules = 0;

static int get_loc(const char *name) {
    for (int i = 0; i < num_locs; i++) {
        if (strcmp(loc_names[i], name) == 0) {
            return i;
        }
    }
    if (num_locs >= MAX_LOCS) {
        fprintf(stderr, "Exceeded MAX_LOCS\n");
        exit(EXIT_FAILURE);
    }
    snprintf(loc_names[num_locs], NAME_LEN, "%s", name);
    return num_locs++;
}

static void parse_line(char *line) {
    char a_name[NAME_LEN], b_name[NAME_LEN], c_name[NAME_LEN];
    long long x, y;

    if (sscanf(line, " %63s is at %lld,%lld", a_name, &x, &y) == 3) {
        Rule r = {RULE_AT, get_loc(a_name), -1, -1, x, y};
        rules[num_rules++] = r;
        return;
    }

    if (sscanf(line, " %63s is %lld,%lld from %63s", a_name, &x, &y, b_name) == 4) {
        Rule r = {RULE_FROM, get_loc(a_name), get_loc(b_name), -1, x, y};
        rules[num_rules++] = r;
        return;
    }

    if (sscanf(line, " %63s is between %63s and %63s", a_name, b_name, c_name) == 3) {
        Rule r = {RULE_BETWEEN, get_loc(a_name), get_loc(b_name), get_loc(c_name), 0, 0};
        rules[num_rules++] = r;
        return;
    }
}

static long long solve_part1(void) {
    int *known = calloc((size_t)num_locs, sizeof(int));
    long long *kx = calloc((size_t)num_locs, sizeof(long long));
    long long *ky = calloc((size_t)num_locs, sizeof(long long));
    if (!known || !kx || !ky) {
        perror("calloc");
        exit(EXIT_FAILURE);
    }

    int shovel = get_loc("SHOVEL");
    int changed = 1;
    while (changed && !known[shovel]) {
        changed = 0;
        for (int i = 0; i < num_rules; i++) {
            const Rule *r = &rules[i];
            if (r->kind == RULE_AT) {
                if (!known[r->a]) {
                    known[r->a] = 1;
                    kx[r->a] = r->dx;
                    ky[r->a] = r->dy;
                    changed = 1;
                }
            } else if (r->kind == RULE_FROM) {
                if (!known[r->a] && known[r->b]) {
                    known[r->a] = 1;
                    kx[r->a] = kx[r->b] + r->dx;
                    ky[r->a] = ky[r->b] + r->dy;
                    changed = 1;
                }
            } else if (r->kind == RULE_BETWEEN) {
                if (!known[r->a] && known[r->b] && known[r->c]) {
                    long long sx = kx[r->b] + kx[r->c];
                    long long sy = ky[r->b] + ky[r->c];
                    if (sx % 2 == 0 && sy % 2 == 0) {
                        known[r->a] = 1;
                        kx[r->a] = sx / 2;
                        ky[r->a] = sy / 2;
                        changed = 1;
                    }
                }
            }
        }
    }

    long long ans = -1;
    if (known[shovel]) {
        printf("Part 1: %lld,%lld\n", kx[shovel], ky[shovel]);
        ans = 1;
    } else {
        printf("Part 1: unresolved\n");
    }

    free(known);
    free(kx);
    free(ky);
    return ans;
}

static void solve_part2(void) {
    int n = num_locs;
    int m = num_rules;
    if (n == 0 || m == 0) {
        printf("Part 2: unresolved\n");
        return;
    }

    /* Augmented matrix: m rows, n columns + 1 RHS column */
    int cols = n + 1;
    long double *ax = calloc((size_t)m * (size_t)cols, sizeof(long double));
    long double *ay = calloc((size_t)m * (size_t)cols, sizeof(long double));
    if (!ax || !ay) {
        perror("calloc");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < m; i++) {
        const Rule *r = &rules[i];
        size_t base = (size_t)i * (size_t)cols;
        if (r->kind == RULE_AT) {
            ax[base + (size_t)r->a] = 1.0L;
            ay[base + (size_t)r->a] = 1.0L;
            ax[base + (size_t)n] = (long double)r->dx;
            ay[base + (size_t)n] = (long double)r->dy;
        } else if (r->kind == RULE_FROM) {
            ax[base + (size_t)r->a] = 1.0L;
            ax[base + (size_t)r->b] = -1.0L;
            ay[base + (size_t)r->a] = 1.0L;
            ay[base + (size_t)r->b] = -1.0L;
            ax[base + (size_t)n] = (long double)r->dx;
            ay[base + (size_t)n] = (long double)r->dy;
        } else if (r->kind == RULE_BETWEEN) {
            ax[base + (size_t)r->a] = 2.0L;
            ax[base + (size_t)r->b] = -1.0L;
            ax[base + (size_t)r->c] = -1.0L;
            ay[base + (size_t)r->a] = 2.0L;
            ay[base + (size_t)r->b] = -1.0L;
            ay[base + (size_t)r->c] = -1.0L;
            ax[base + (size_t)n] = 0.0L;
            ay[base + (size_t)n] = 0.0L;
        }
    }

    long double *mat[2] = {ax, ay};
    long double *sol[2] = {
        calloc((size_t)n, sizeof(long double)),
        calloc((size_t)n, sizeof(long double))
    };
    int *solved[2] = {
        calloc((size_t)n, sizeof(int)),
        calloc((size_t)n, sizeof(int))
    };

    for (int axis = 0; axis < 2; axis++) {
        long double *aug = mat[axis];
        int *pivot_row = malloc((size_t)n * sizeof(int));
        for (int c = 0; c < n; c++) {
            pivot_row[c] = -1;
        }

        int row = 0;
        for (int col = 0; col < n && row < m; col++) {
            int best = -1;
            long double best_val = 1e-12L;
            for (int r = row; r < m; r++) {
                long double v = fabsl(aug[(size_t)r * (size_t)cols + (size_t)col]);
                if (v > best_val) {
                    best_val = v;
                    best = r;
                }
            }
            if (best == -1) {
                continue;
            }
            if (best != row) {
                for (int k = col; k < cols; k++) {
                    long double tmp = aug[(size_t)row * (size_t)cols + (size_t)k];
                    aug[(size_t)row * (size_t)cols + (size_t)k] = aug[(size_t)best * (size_t)cols + (size_t)k];
                    aug[(size_t)best * (size_t)cols + (size_t)k] = tmp;
                }
            }

            long double piv = aug[(size_t)row * (size_t)cols + (size_t)col];
            for (int k = col; k < cols; k++) {
                aug[(size_t)row * (size_t)cols + (size_t)k] /= piv;
            }

            for (int r = 0; r < m; r++) {
                if (r == row) {
                    continue;
                }
                long double factor = aug[(size_t)r * (size_t)cols + (size_t)col];
                if (fabsl(factor) > 0.0L) {
                    for (int k = col; k < cols; k++) {
                        aug[(size_t)r * (size_t)cols + (size_t)k] -= factor * aug[(size_t)row * (size_t)cols + (size_t)k];
                    }
                }
            }

            pivot_row[col] = row;
            row++;
        }

        /* A variable is uniquely determined if its pivot row has no other non-zero entries */
        for (int col = 0; col < n; col++) {
            int pr = pivot_row[col];
            if (pr == -1) {
                continue;
            }
            int unique = 1;
            for (int other = 0; other < n; other++) {
                if (other == col) {
                    continue;
                }
                if (fabsl(aug[(size_t)pr * (size_t)cols + (size_t)other]) > 1e-9L) {
                    unique = 0;
                    break;
                }
            }
            if (unique) {
                sol[axis][col] = aug[(size_t)pr * (size_t)cols + (size_t)n];
                solved[axis][col] = 1;
            }
        }

        free(pivot_row);
    }

    int target_x = -1;
    for (int i = 0; i < num_locs; i++) {
        if (strcmp(loc_names[i], "X") == 0) {
            target_x = i;
            break;
        }
    }

    if (target_x >= 0 && solved[0][target_x] && solved[1][target_x]) {
        long long ans_x = llroundl(sol[0][target_x]);
        long long ans_y = llroundl(sol[1][target_x]);
        printf("Part 2: %lld,%lld\n", ans_x, ans_y);
    } else {
        printf("Part 2: unresolved\n");
    }

    free(sol[0]);
    free(sol[1]);
    free(solved[0]);
    free(solved[1]);
    free(ax);
    free(ay);
}

int main(void) {
    char *line = NULL;
    size_t cap = 0;
    ssize_t nread;

    while ((nread = getline(&line, &cap, stdin)) != -1) {
        if (nread > 0) {
            parse_line(line);
        }
    }
    free(line);

    solve_part1();
    solve_part2();

    return 0;
}
