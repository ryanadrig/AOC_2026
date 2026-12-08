#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NODES 16384
#define MAX_DEG 4

typedef struct {
    int id;
    int deg;
    int adj[MAX_DEG];
} Node;

static Node nodes[MAX_NODES];
static int num_nodes = 0;

static int get_or_add_node(int id) {
    for (int i = 0; i < num_nodes; i++) {
        if (nodes[i].id == id) {
            return i;
        }
    }
    if (num_nodes >= MAX_NODES) {
        fprintf(stderr, "Exceeded MAX_NODES\n");
        exit(EXIT_FAILURE);
    }
    int idx = num_nodes++;
    nodes[idx].id = id;
    nodes[idx].deg = 0;
    return idx;
}

static void add_edge(int u, int v) {
    if (u == v) {
        return;
    }
    for (int i = 0; i < nodes[u].deg; i++) {
        if (nodes[u].adj[i] == v) {
            return;
        }
    }
    if (nodes[u].deg < MAX_DEG) {
        nodes[u].adj[nodes[u].deg++] = v;
    }
    for (int i = 0; i < nodes[v].deg; i++) {
        if (nodes[v].adj[i] == u) {
            return;
        }
    }
    if (nodes[v].deg < MAX_DEG) {
        nodes[v].adj[nodes[v].deg++] = u;
    }
}

static void bfs(int start, int *dist) {
    for (int i = 0; i < num_nodes; i++) {
        dist[i] = -1;
    }
    int *q = malloc((size_t)num_nodes * sizeof(int));
    if (!q) {
        perror("malloc");
        exit(EXIT_FAILURE);
    }
    int head = 0, tail = 0;
    dist[start] = 0;
    q[tail++] = start;

    while (head < tail) {
        int cur = q[head++];
        int nd = dist[cur] + 1;
        for (int i = 0; i < nodes[cur].deg; i++) {
            int nxt = nodes[cur].adj[i];
            if (dist[nxt] == -1) {
                dist[nxt] = nd;
                q[tail++] = nxt;
            }
        }
    }
    free(q);
}

static int find_node_by_id(int target_id) {
    for (int i = 0; i < num_nodes; i++) {
        if (nodes[i].id == target_id) {
            return i;
        }
    }
    return -1;
}

/* Solve 2x2 linear system:
 * a11 * x + a12 * y = b1
 * a21 * x + a22 * y = b2
 */
static void solve_2x2(double a11, double a12, double b1,
                      double a21, double a22, double b2,
                      double *x, double *y) {
    double det = a11 * a22 - a12 * a21;
    *x = (b1 * a22 - a12 * b2) / det;
    *y = (a11 * b2 - b1 * a21) / det;
}

int main(void) {
    char *line = NULL;
    size_t cap = 0;
    ssize_t nread;

    while ((nread = getline(&line, &cap, stdin)) != -1) {
        char *dash = strchr(line, '-');
        if (!dash) {
            continue;
        }
        *dash = '\0';
        int from_id = atoi(line);
        int u = get_or_add_node(from_id);

        char *p = dash + 1;
        while (*p != '\0') {
            while (*p == ',' || *p == ' ' || *p == '\r' || *p == '\n' || *p == '\t') {
                p++;
            }
            if (*p == '\0') {
                break;
            }
            char *endptr = NULL;
            long val = strtol(p, &endptr, 10);
            if (endptr == p) {
                p++;
                continue;
            }
            int v = get_or_add_node((int)val);
            add_edge(u, v);
            p = endptr;
        }
    }
    free(line);

    int side = (int)llround(sqrt((double)num_nodes));
    int corners[4];
    int n_corners = 0;
    for (int i = 0; i < num_nodes && n_corners < 4; i++) {
        if (nodes[i].deg == 2) {
            corners[n_corners++] = i;
        }
    }

    int *d0 = malloc((size_t)num_nodes * sizeof(int));
    int *d1 = malloc((size_t)num_nodes * sizeof(int));
    int *d2 = malloc((size_t)num_nodes * sizeof(int));
    int *d3 = malloc((size_t)num_nodes * sizeof(int));
    int *row = malloc((size_t)num_nodes * sizeof(int));
    int *col = malloc((size_t)num_nodes * sizeof(int));

    bfs(corners[0], d0);
    bfs(corners[1], d1);
    bfs(corners[2], d2);
    bfs(corners[3], d3);

    /* Anchor corner[0] at (0, 0), and pick an adjacent corner at distance side - 1 as (0, side - 1) */
    int right_corner = -1;
    for (int i = 1; i < n_corners; i++) {
        if (d0[corners[i]] == side - 1) {
            right_corner = corners[i];
            break;
        }
    }
    int *d_right = (right_corner == corners[1]) ? d1 :
                   (right_corner == corners[2]) ? d2 : d3;

    int target_dist = side - 1;
    int center_idx = -1;

    for (int i = 0; i < num_nodes; i++) {
        /* For (r, c) with origin (0, 0) and right corner (0, side - 1):
         * d0 = r + c, d_right = r + (side - 1 - c)
         */
        int r = (d0[i] + d_right[i] - (side - 1)) / 2;
        int c = d0[i] - r;
        row[i] = r;
        col[i] = c;

        if (d0[i] == target_dist && d1[i] == target_dist &&
            d2[i] == target_dist && d3[i] == target_dist) {
            center_idx = i;
        }
    }

    printf("Part 1: %d\n", center_idx >= 0 ? nodes[center_idx].id : -1);

    /* Part 2: Affine transform from grid (r, c) -> world (x, y) using pins 1, 2, 3.
     * Adjust target (X, Y) pairs below if your puzzle input uses different pin coordinates.
     */
    int pin_ids[3] = {1, 2, 3};
    double wx[3] = {0.0, 1.0, 0.0};
    double wy[3] = {0.0, 0.0, 1.0};

    int p0 = find_node_by_id(pin_ids[0]);
    int p1 = find_node_by_id(pin_ids[1]);
    int p2 = find_node_by_id(pin_ids[2]);

    if (p0 >= 0 && p1 >= 0 && p2 >= 0) {
        double dr1 = (double)(row[p1] - row[p0]);
        double dc1 = (double)(col[p1] - col[p0]);
        double dr2 = (double)(row[p2] - row[p0]);
        double dc2 = (double)(col[p2] - col[p0]);

        double dx1 = wx[1] - wx[0];
        double dx2 = wx[2] - wx[0];
        double dy1 = wy[1] - wy[0];
        double dy2 = wy[2] - wy[0];

        double ax, bx, ay, by;
        solve_2x2(dr1, dc1, dx1, dr2, dc2, dx2, &ax, &bx);
        solve_2x2(dr1, dc1, dy1, dr2, dc2, dy2, &ay, &by);

        int q = find_node_by_id(2026);
        if (q >= 0) {
            double gr = (double)(row[q] - row[p0]);
            double gc = (double)(col[q] - col[p0]);
            long long ans_x = llround(wx[0] + ax * gr + bx * gc);
            long long ans_y = llround(wy[0] + ay * gr + by * gc);
            printf("Part 2: %lld,%lld\n", ans_x, ans_y);
        }
    }

    free(d0);
    free(d1);
    free(d2);
    free(d3);
    free(row);
    free(col);
    return 0;
}
