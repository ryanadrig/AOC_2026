#define _POSIX_C_SOURCE 200809L
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ROBOTS 16
#define MAX_GRID   4096

typedef struct {
    int r, c;
} Pos;

typedef struct {
    int rows, cols;
    char *cells;          /* rows * cols */
    int *dist_shelter;    /* multi-source BFS from 'S' */
    Pos robots[MAX_ROBOTS];
    int n_robots;
    int n_shelters;
} Region;

typedef struct {
    uint8_t pos[MAX_ROBOTS]; /* flattened index r * cols + c */
} State;

typedef struct {
    int g;
    int f;
    State s;
} HeapNode;

typedef struct {
    uint64_t key;
    State s;
    int best_g;
    uint8_t used;
} SeenSlot;

static int cmp_u8(const void *a, const void *b) {
    uint8_t x = *(const uint8_t *)a;
    uint8_t y = *(const uint8_t *)b;
    return (x > y) - (x < y);
}

static uint64_t hash_state(const State *s, int n) {
    uint64_t h = 14695981039346656037ULL;
    for (int i = 0; i < n; i++) {
        h ^= s->pos[i];
        h *= 1099511628211ULL;
    }
    return h ? h : 1;
}

static int state_eq(const State *a, const State *b, int n) {
    return memcmp(a->pos, b->pos, (size_t)n) == 0;
}

static int heuristic(const Region *reg, const State *s) {
    int mx = 0;
    for (int i = 0; i < reg->n_robots; i++) {
        int d = reg->dist_shelter[s->pos[i]];
        if (d < 0) return INT_MAX / 4;
        if (d > mx) mx = d;
    }
    return mx;
}

static int all_in_shelter(const Region *reg, const State *s) {
    for (int i = 0; i < reg->n_robots; i++) {
        if (reg->cells[s->pos[i]] != 'S') return 0;
    }
    return 1;
}

static void compute_shelter_distances(Region *reg) {
    int n = reg->rows * reg->cols;
    reg->dist_shelter = malloc((size_t)n * sizeof(int));
    int *q = malloc((size_t)n * sizeof(int));
    if (!reg->dist_shelter || !q) {
        perror("malloc");
        exit(1);
    }
    for (int i = 0; i < n; i++) reg->dist_shelter[i] = -1;

    int head = 0, tail = 0;
    for (int i = 0; i < n; i++) {
        if (reg->cells[i] == 'S') {
            reg->dist_shelter[i] = 0;
            q[tail++] = i;
        }
    }

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    while (head < tail) {
        int idx = q[head++];
        int r = idx / reg->cols;
        int c = idx % reg->cols;
        int nd = reg->dist_shelter[idx] + 1;
        for (int d = 0; d < 4; d++) {
            int nr = r + dr[d], nc = c + dc[d];
            if (nr < 0 || nr >= reg->rows || nc < 0 || nc >= reg->cols) continue;
            int nidx = nr * reg->cols + nc;
            if (reg->cells[nidx] == '#' || reg->dist_shelter[nidx] != -1) continue;
            reg->dist_shelter[nidx] = nd;
            q[tail++] = nidx;
        }
    }
    free(q);
}

static unsigned long long solve_part1_region(const Region *reg) {
    unsigned long long sum = 0;
    for (int i = 0; i < reg->n_robots; i++) {
        int idx = reg->robots[i].r * reg->cols + reg->robots[i].c;
        int d = reg->dist_shelter[idx];
        if (d < 0) {
            fprintf(stderr, "unreachable shelter in part 1\n");
            exit(1);
        }
        sum += (unsigned long long)d;
    }
    return sum;
}

static void heap_push(HeapNode *h, int *sz, int *cap, HeapNode v) {
    if (*sz == *cap) {
        *cap *= 2;
        h = realloc(h, (size_t)(*cap) * sizeof(HeapNode)); /* note: caller holds pointer */
    }
    int i = (*sz)++;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (h[p].f <= v.f) break;
        h[i] = h[p];
        i = p;
    }
    h[i] = v;
}

static unsigned long long solve_part2_region(const Region *reg) {
    State start;
    memset(&start, 0, sizeof(start));
    for (int i = 0; i < reg->n_robots; i++) {
        start.pos[i] = (uint8_t)(reg->robots[i].r * reg->cols + reg->robots[i].c);
    }
    qsort(start.pos, (size_t)reg->n_robots, sizeof(uint8_t), cmp_u8);

    if (all_in_shelter(reg, &start)) return 0;

    size_t seen_cap = 1u << 20;
    SeenSlot *seen = calloc(seen_cap, sizeof(SeenSlot));
    size_t seen_cnt = 0;

    int heap_cap = 1 << 18;
    int heap_sz = 0;
    HeapNode *heap = malloc((size_t)heap_cap * sizeof(HeapNode));
    if (!seen || !heap) {
        perror("alloc");
        exit(1);
    }

    uint64_t h0 = hash_state(&start, reg->n_robots);
    size_t slot = (size_t)h0 & (seen_cap - 1);
    seen[slot] = (SeenSlot){.key = h0, .s = start, .best_g = 0, .used = 1};
    seen_cnt = 1;

    heap[heap_sz++] = (HeapNode){.g = 0, .f = heuristic(reg, &start), .s = start};

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    unsigned long long ans = 0;
    int found = 0;

    while (heap_sz > 0) {
        HeapNode cur = heap[0];
        heap[0] = heap[--heap_sz];
        int i = 0;
        while (1) {
            int l = 2 * i + 1, r = 2 * i + 2, m = i;
            if (l < heap_sz && heap[l].f < heap[m].f) m = l;
            if (r < heap_sz && heap[r].f < heap[m].f) m = r;
            if (m == i) break;
            HeapNode tmp = heap[i];
            heap[i] = heap[m];
            heap[m] = tmp;
            i = m;
        }

        if (all_in_shelter(reg, &cur.s)) {
            ans = (unsigned long long)cur.g;
            found = 1;
            break;
        }

        uint64_t cur_h = hash_state(&cur.s, reg->n_robots);
        size_t sidx = (size_t)cur_h & (seen_cap - 1);
        int stale = 0;
        while (seen[sidx].used) {
            if (seen[sidx].key == cur_h && state_eq(&seen[sidx].s, &cur.s, reg->n_robots)) {
                if (cur.g > seen[sidx].best_g) stale = 1;
                break;
            }
            sidx = (sidx + 1) & (seen_cap - 1);
        }
        if (stale) continue;

        for (int dir = 0; dir < 4; dir++) {
            State nxt = cur.s;
            for (int k = 0; k < reg->n_robots; k++) {
                int idx = nxt.pos[k];
                int r = idx / reg->cols;
                int c = idx % reg->cols;
                int nr = r + dr[dir], nc = c + dc[dir];
                if (nr >= 0 && nr < reg->rows && nc >= 0 && nc < reg->cols) {
                    int nidx = nr * reg->cols + nc;
                    if (reg->cells[nidx] != '#') nxt.pos[k] = (uint8_t)nidx;
                }
            }
            qsort(nxt.pos, (size_t)reg->n_robots, sizeof(uint8_t), cmp_u8);

            int ng = cur.g + 1;
            uint64_t nh = hash_state(&nxt, reg->n_robots);

            if ((seen_cnt + 1) * 10 >= seen_cap * 7) {
                size_t new_cap = seen_cap * 2;
                SeenSlot *ns = calloc(new_cap, sizeof(SeenSlot));
                for (size_t j = 0; j < seen_cap; j++) {
                    if (!seen[j].used) continue;
                    size_t p = (size_t)seen[j].key & (new_cap - 1);
                    while (ns[p].used) p = (p + 1) & (new_cap - 1);
                    ns[p] = seen[j];
                }
                free(seen);
                seen = ns;
                seen_cap = new_cap;
            }

            size_t p = (size_t)nh & (seen_cap - 1);
            int improve = 0;
            while (seen[p].used) {
                if (seen[p].key == nh && state_eq(&seen[p].s, &nxt, reg->n_robots)) {
                    if (ng < seen[p].best_g) {
                        seen[p].best_g = ng;
                        improve = 1;
                    }
                    break;
                }
                p = (p + 1) & (seen_cap - 1);
            }
            if (!seen[p].used) {
                seen[p] = (SeenSlot){.key = nh, .s = nxt, .best_g = ng, .used = 1};
                seen_cnt++;
                improve = 1;
            }

            if (improve) {
                int hval = heuristic(reg, &nxt);
                if (hval < INT_MAX / 4) {
                    if (heap_sz == heap_cap) {
                        heap_cap *= 2;
                        HeapNode *nhp = realloc(heap, (size_t)heap_cap * sizeof(HeapNode));
                        if (!nhp) {
                            perror("realloc");
                            exit(1);
                        }
                        heap = nhp;
                    }
                    HeapNode node = {.g = ng, .f = ng + hval, .s = nxt};
                    int hi = heap_sz++;
                    while (hi > 0) {
                        int pr = (hi - 1) / 2;
                        if (heap[pr].f <= node.f) break;
                        heap[hi] = heap[pr];
                        hi = pr;
                    }
                    heap[hi] = node;
                }
            }
        }
    }

    free(seen);
    free(heap);

    if (!found) {
        fprintf(stderr, "no broadcast path found in part 2\n");
        exit(1);
    }
    return ans;
}

static int parse_region(char **lines, int n_lines, Region *reg) {
    memset(reg, 0, sizeof(*reg));
    reg->rows = n_lines;
    reg->cols = (int)strlen(lines[0]);
    reg->cells = malloc((size_t)(reg->rows * reg->cols));
    if (!reg->cells) return -1;

    for (int r = 0; r < reg->rows; r++) {
        for (int c = 0; c < reg->cols; c++) {
            char ch = lines[r][c];
            reg->cells[r * reg->cols + c] = ch;
            if (ch == '@') {
                if (reg->n_robots >= MAX_ROBOTS) {
                    fprintf(stderr, "increase MAX_ROBOTS\n");
                    return -1;
                }
                reg->robots[reg->n_robots++] = (Pos){r, c};
            } else if (ch == 'S') {
                reg->n_shelters++;
            }
        }
    }
    compute_shelter_distances(reg);
    return 0;
}

int main(int argc, char **argv) {
    FILE *fp = (argc > 1) ? fopen(argv[1], "rb") : stdin;
    if (!fp) {
        perror("fopen");
        return 1;
    }

    char *lines[MAX_GRID];
    int n_lines = 0;
    char *line = NULL;
    size_t cap = 0;
    ssize_t len;

    unsigned long long prod1 = 1, prod2 = 1;
    int regions = 0;

    while ((len = getline(&line, &cap, fp)) != -1) {
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0) {
            if (n_lines > 0) {
                Region reg;
                if (parse_region(lines, n_lines, &reg) != 0) return 1;
                prod1 *= solve_part1_region(&reg);
                prod2 *= solve_part2_region(&reg);
                regions++;
                free(reg.cells);
                free(reg.dist_shelter);
                for (int i = 0; i < n_lines; i++) free(lines[i]);
                n_lines = 0;
            }
            continue;
        }
        lines[n_lines] = malloc((size_t)len + 1);
        memcpy(lines[n_lines], line, (size_t)len + 1);
        n_lines++;
    }

    if (n_lines > 0) {
        Region reg;
        if (parse_region(lines, n_lines, &reg) != 0) return 1;
        prod1 *= solve_part1_region(&reg);
        prod2 *= solve_part2_region(&reg);
        regions++;
        free(reg.cells);
        free(reg.dist_shelter);
        for (int i = 0; i < n_lines; i++) free(lines[i]);
    }

    free(line);
    if (fp != stdin) fclose(fp);

    if (regions == 0) {
        fprintf(stderr, "empty input\n");
        return 1;
    }

    printf("Part 1: %llu\n", prod1);
    printf("Part 2: %llu\n", prod2);
    return 0;
}
