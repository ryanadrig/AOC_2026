#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { UP = 1, RIGHT = 2, DOWN = 4, LEFT = 8 };

typedef struct { int node, edge, dir; } Link;
typedef struct { int r, c, shape, degree; Link link[4]; } Node;
typedef struct { int a, b; } Edge;
typedef struct { Node *nodes; Edge *edges; int n_nodes, n_edges; } Board;

typedef struct { int *slot; int old; } Undo;
typedef struct { int edge, node; size_t mark; } Frame;

typedef struct {
    const Board *board;
    bool loops;                       /* part 2 rules */
    int *state;                       /* per edge: 0 unknown, 1 on, -1 off */
    int *on, *open, *end;             /* per tile */
    int count;                        /* total on-edges */
    Undo *trail;  size_t trail_len, trail_cap;
    int *queue;   size_t queue_len, queue_cap;   /* (edge, value) pairs */
    int *todo;    unsigned char *seen;           /* scratch for connected() */
} Solver;

static void *xcalloc(size_t n, size_t size) {
    void *p = calloc(n ? n : 1, size);
    if (!p) { perror("calloc"); exit(EXIT_FAILURE); }
    return p;
}

static void *xrealloc(void *p, size_t size) {
    p = realloc(p, size);
    if (!p) { perror("realloc"); exit(EXIT_FAILURE); }
    return p;
}

static int shape_of(char ch) {
    switch (ch) {
    case '|': return UP | DOWN;
    case '-': return LEFT | RIGHT;
    case 'F': return DOWN | RIGHT;
    case '7': return DOWN | LEFT;
    case 'L': return UP | RIGHT;
    case 'J': return UP | LEFT;
    default:  return 0;
    }
}

static int cost_of(int mask) {
    switch (mask) {
    case UP | DOWN:     return 2;
    case LEFT | RIGHT:  return 3;
    case DOWN | RIGHT:  return 5;
    case DOWN | LEFT:   return 7;
    case UP | RIGHT:    return 11;
    case UP | LEFT:     return 13;
    default:            return 0;
    }
}

static Board parse(const char *text) {
    int h = 0, w = 0;
    for (const char *p = text + strspn(text, "\r\n"); *p; h++) {
        size_t len = strcspn(p, "\r\n");
        if ((int)len > w) w = (int)len;
        p += len;
        p += strspn(p, "\r\n");
    }

    int *id = xcalloc((size_t)h * w, sizeof *id);
    Board b = {
        .nodes = xcalloc((size_t)h * w, sizeof(Node)),
        .edges = xcalloc((size_t)h * w * 2, sizeof(Edge)),
    };

    int r = 0;
    for (const char *p = text + strspn(text, "\r\n"); *p; r++) {
        size_t len = strcspn(p, "\r\n");
        for (int c = 0; c < w; c++) {
            id[r * w + c] = -1;
            if ((size_t)c >= len || p[c] == '#') continue;
            id[r * w + c] = b.n_nodes;
            b.nodes[b.n_nodes++] = (Node){ .r = r, .c = c, .shape = shape_of(p[c]) };
        }
        p += len;
        p += strspn(p, "\r\n");
    }

    static const struct { int dr, dc, here, there; } step[] = {
        { 0, 1, RIGHT, LEFT }, { 1, 0, DOWN, UP },
    };
    for (int a = 0; a < b.n_nodes; a++) {
        for (int k = 0; k < 2; k++) {
            int r2 = b.nodes[a].r + step[k].dr, c2 = b.nodes[a].c + step[k].dc;
            if (r2 >= h || c2 >= w || id[r2 * w + c2] < 0) continue;
            int o = id[r2 * w + c2], e = b.n_edges++;
            b.edges[e] = (Edge){ a, o };
            Node *x = &b.nodes[a], *y = &b.nodes[o];
            x->link[x->degree++] = (Link){ o, e, step[k].here };
            y->link[y->degree++] = (Link){ a, e, step[k].there };
        }
    }
    free(id);
    return b;
}

static Solver solver_new(const Board *b, bool loops) {
    Solver s = { .board = b, .loops = loops };
    s.state = xcalloc(b->n_edges, sizeof *s.state);
    s.on    = xcalloc(b->n_nodes, sizeof *s.on);
    s.open  = xcalloc(b->n_nodes, sizeof *s.open);
    s.end   = xcalloc(b->n_nodes, sizeof *s.end);
    s.todo  = xcalloc(b->n_nodes, sizeof *s.todo);
    s.seen  = xcalloc(b->n_nodes, 1);
    for (int i = 0; i < b->n_nodes; i++) {
        s.open[i] = b->nodes[i].degree;
        s.end[i] = i;
    }
    return s;
}

static void solver_free(Solver *s) {
    free(s->state); free(s->on); free(s->open); free(s->end);
    free(s->trail); free(s->queue); free(s->todo); free(s->seen);
}

static void put(Solver *s, int *slot, int value) {
    if (s->trail_len == s->trail_cap) {
        s->trail_cap = s->trail_cap ? 2 * s->trail_cap : 4096;
        s->trail = xrealloc(s->trail, s->trail_cap * sizeof *s->trail);
    }
    s->trail[s->trail_len++] = (Undo){ slot, *slot };
    *slot = value;
}

static void undo(Solver *s, size_t mark) {
    while (s->trail_len > mark) {
        Undo u = s->trail[--s->trail_len];
        *u.slot = u.old;
    }
}

static void push(Solver *s, int edge, int value) {
    if (s->queue_len + 2 > s->queue_cap) {
        s->queue_cap = s->queue_cap ? 2 * s->queue_cap : 4096;
        s->queue = xrealloc(s->queue, s->queue_cap * sizeof *s->queue);
    }
    s->queue[s->queue_len++] = edge;
    s->queue[s->queue_len++] = value;
}

static bool rules(Solver *s, int x) {
    int used = s->on[x], free_ = s->open[x];
    if (used + free_ < 2) return false;
    if (free_ && (used == 2 || used + free_ == 2)) {
        const Node *n = &s->board->nodes[x];
        for (int k = 0; k < n->degree; k++)
            if (s->state[n->link[k].edge] == 0)
                push(s, n->link[k].edge, used == 2 ? -1 : 1);
    }
    return true;
}

static bool propagate(Solver *s) {
    const Board *b = s->board;
    while (s->queue_len) {
        int value = s->queue[--s->queue_len];
        int e = s->queue[--s->queue_len];
        if (s->state[e] == value) continue;
        if (s->state[e] != 0) goto fail;

        int x = b->edges[e].a, y = b->edges[e].b;
        put(s, &s->state[e], value);
        put(s, &s->open[x], s->open[x] - 1);
        put(s, &s->open[y], s->open[y] - 1);

        if (value == 1) {
            if (s->on[x] == 2 || s->on[y] == 2) goto fail;
            put(s, &s->on[x], s->on[x] + 1);
            put(s, &s->on[y], s->on[y] + 1);
            put(s, &s->count, s->count + 1);

            if (s->loops) {
                int ex = s->end[x], ey = s->end[y];
                if (ex == y) {
                    if (s->count != b->n_nodes) goto fail;   /* loop closed too early */
                } else {
                    put(s, &s->end[ex], ey);
                    put(s, &s->end[ey], ex);
                    if (s->count + 1 < b->n_nodes) {         /* joining the ends = small loop */
                        const Node *n = &b->nodes[ex];
                        for (int k = 0; k < n->degree; k++)
                            if (n->link[k].node == ey && s->state[n->link[k].edge] == 0)
                                push(s, n->link[k].edge, -1);
                    }
                }
            }
        }
        if (!rules(s, x) || !rules(s, y)) goto fail;
    }
    return true;
fail:
    s->queue_len = 0;
    return false;
}

static bool connected(Solver *s) {
    const Board *b = s->board;
    memset(s->seen, 0, b->n_nodes);
    int top = 0, reached = 1;
    s->seen[0] = 1;
    s->todo[top++] = 0;
    while (top) {
        const Node *n = &b->nodes[s->todo[--top]];
        for (int k = 0; k < n->degree; k++) {
            const Link *l = &n->link[k];
            if (s->seen[l->node] || s->state[l->edge] == -1) continue;
            s->seen[l->node] = 1;
            reached++;
            s->todo[top++] = l->node;
        }
    }
    return reached == b->n_nodes;
}

static bool seed(Solver *s) {
    const Board *b = s->board;
    for (int x = 0; x < b->n_nodes; x++) {
        const Node *n = &b->nodes[x];
        if (n->shape) {
            int sides = 0;
            for (int k = 0; k < n->degree; k++) {
                sides |= n->link[k].dir;
                push(s, n->link[k].edge, (n->shape & n->link[k].dir) ? 1 : -1);
            }
            if (n->shape & ~sides) { s->queue_len = 0; return false; }
        }
        if (!rules(s, x)) { s->queue_len = 0; return false; }
    }
    return propagate(s);
}

static bool search(Solver *s) {
    const Board *b = s->board;
    if (!connected(s)) return false;

    /* Each live guess pins down a different tile, so depth <= n_nodes. */
    Frame *stack = xcalloc(b->n_nodes, sizeof *stack);
    size_t depth = 0;
    bool solved = true;

    for (int lo = 0;;) {
        while (lo < b->n_nodes && !s->open[lo]) lo++;
        if (lo == b->n_nodes) break;

        const Node *n = &b->nodes[lo];
        int e = -1;
        for (int k = 0; k < n->degree && e < 0; k++)
            if (s->state[n->link[k].edge] == 0) e = n->link[k].edge;

        stack[depth++] = (Frame){ e, lo, s->trail_len };
        push(s, e, 1);
        bool ok = propagate(s) && connected(s);

        while (!ok) {
            if (depth == 0) { solved = false; goto done; }
            Frame f = stack[--depth];
            undo(s, f.mark);
            lo = f.node;
            push(s, f.edge, -1);
            ok = propagate(s) && connected(s);
        }
    }
done:
    free(stack);
    return solved;
}

static long long print_time(const Solver *s) {
    long long total = 0;
    for (int x = 0; x < s->board->n_nodes; x++) {
        if (s->open[x]) continue;   /* shape not pinned down */
        const Node *n = &s->board->nodes[x];
        int mask = 0;
        for (int k = 0; k < n->degree; k++)
            if (s->state[n->link[k].edge] == 1) mask |= n->link[k].dir;
        total += cost_of(mask) * (1 + n->r + 1000LL * n->c);
    }
    return total;
}

static long long solve(const char *text, bool loops) {
    Board board = parse(text);
    Solver s = solver_new(&board, loops);
    long long result = -1;
    if (seed(&s) && (!loops || search(&s)))
        result = print_time(&s);
    solver_free(&s);
    free(board.nodes);
    free(board.edges);
    return result;
}

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    char *buf = xcalloc((size_t)size + 1, 1);
    size_t got = fread(buf, 1, (size_t)size, f);
    buf[got] = '\0';
    fclose(f);
    return buf;
}

int main(int argc, char **argv) {
    static const struct { const char *text; long long p1, p2; } examples[] = {
        { "...#..\n......\nF...F.\nL..7..\n......\n...#..", 290521, 662985 },
        { "F-7\n|#|\nL-J", 50104, 50104 },
        { "..........\n.|.F..|...\n..|....-..\n...L.F-..J\nL...#...-.\n"
          ".....-...|\n..7#L..|..\n|.........\n..||..-.-.\n..........",
          1853455, 2663193 },
    };
    for (size_t i = 0; i < sizeof examples / sizeof *examples; i++) {
        long long p1 = solve(examples[i].text, false);
        long long p2 = solve(examples[i].text, true);
        if (p1 != examples[i].p1 || p2 != examples[i].p2) {
            fprintf(stderr, "example %zu failed: got %lld / %lld\n", i + 1, p1, p2);
            return EXIT_FAILURE;
        }
    }

    const char *path = argc > 1 ? argv[1] : "input.txt";
    char *text = read_file(path);
    if (!text) { perror(path); return EXIT_FAILURE; }
    printf("Part 1: %lld\nPart 2: %lld\n", solve(text, false), solve(text, true));
    free(text);
    return EXIT_SUCCESS;
}
