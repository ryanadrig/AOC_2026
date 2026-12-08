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

/* Apply one of the 8 square symmetries (flipx in {0,1}, rot in {0,1,2,3} * 90 deg CCW) */
static void apply_d4(int flipx, int rot, long long r, long long c, long long *ox, long long *oy) {
    long long x = flipx ? -c : c;
    long long y = r;
    for (int k = 0; k < (rot & 3); k++) {
        long long nx = -y;
        long long ny = x;
        x = nx;
        y = ny;
    }
    *ox = x;
    *oy = y;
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

    /* Set target (X, Y) coordinates for lights 1, 2, and 3 from your Part 2 prompt. */
    int pin_ids[3] = {1, 2, 3};
    long long tx[3] = {47, 29, 56};
    long long ty[3] = {30, 59, 35};

    int p[3] = {
        find_node_by_id(pin_ids[0]),
        find_node_by_id(pin_ids[1]),
        find_node_by_id(pin_ids[2])
    };
    int q = find_node_by_id(2026);

    if (p[0] >= 0 && p[1] >= 0 && p[2] >= 0 && q >= 0) {
        int found = 0;
        for (int flipx = 0; flipx <= 1 && !found; flipx++) {
            for (int rot = 0; rot < 4 && !found; rot++) {
                long long rx[3], ry[3];
                for (int i = 0; i < 3; i++) {
                    apply_d4(flipx, rot, row[p[i]], col[p[i]], &rx[i], &ry[i]);
                }
                long long shift_x = tx[0] - rx[0];
                long long shift_y = ty[0] - ry[0];

                if (rx[1] + shift_x == tx[1] && ry[1] + shift_y == ty[1] &&
                    rx[2] + shift_x == tx[2] && ry[2] + shift_y == ty[2]) {
                    long long qx, qy;
                    apply_d4(flipx, rot, row[q], col[q], &qx, &qy);
                    printf("Part 2: %lld,%lld\n", qx + shift_x, qy + shift_y);
                    found = 1;
                }
            }
        }
        if (!found) {
            fprintf(stderr, "No matching symmetry found; verify pin target coordinates in tx/ty.\n");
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
