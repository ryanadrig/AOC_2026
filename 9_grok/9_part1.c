#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#define MAXR 200
#define MAXC 200

char g[MAXR][MAXC];
int R, C;

int base(char c) {
    switch (c) {
        case '|': return 2;
        case '-': return 3;
        case 'F': return 5;
        case '7': return 7;
        case 'L': return 11;
        case 'J': return 13;
        default:  return 0;
    }
}

bool connects(char c, int dr, int dc) {
    if (c == '|') return (dr && !dc);
    if (c == '-') return (!dr && dc);
    if (c == 'F') return (dr > 0 && !dc) || (!dr && dc > 0);
    if (c == '7') return (dr > 0 && !dc) || (!dr && dc < 0);
    if (c == 'L') return (dr < 0 && !dc) || (!dr && dc > 0);
    if (c == 'J') return (dr < 0 && !dc) || (!dr && dc < 0);
    return false;
}

bool valid(int r, int c, char shape) {
    int dirs[4][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    int need = 0;
    for (int i = 0; i < 4; i++) {
        int nr = r + dirs[i][0], nc = c + dirs[i][1];
        bool want = connects(shape, dirs[i][0], dirs[i][1]);
        if (want) need++;
        if (nr < 0 || nr >= R || nc < 0 || nc >= C || g[nr][nc] == '#') {
            if (want) return false;
            continue;
        }
        char nb = g[nr][nc];
        if (nb != '.') {
            bool nb_connects = connects(nb, -dirs[i][0], -dirs[i][1]);
            if (want != nb_connects) return false;
        }
    }
    return need == 2;
}

bool deduce() {
    bool changed = false;
    char shapes[] = "|-F7LJ";
    for (int r = 0; r < R; r++)
        for (int c = 0; c < C; c++)
            if (g[r][c] == '.') {
                char only = 0;
                int cnt = 0;
                for (int i = 0; shapes[i]; i++)
                    if (valid(r, c, shapes[i])) {
                        only = shapes[i];
                        cnt++;
                    }
                if (cnt == 1) {
                    g[r][c] = only;
                    changed = true;
                }
            }
    return changed;
}

long long score() {
    long long s = 0;
    for (int r = 0; r < R; r++)
        for (int c = 0; c < C; c++)
            s += (long long)base(g[r][c]) * (1 + r + 1000LL * c);
    return s;
}

int main() {
    while (fgets(g[R], MAXC, stdin)) {
        g[R][strcspn(g[R], "\n")] = 0;
        if (g[R][0]) R++;
    }
    C = strlen(g[0]);
    while (deduce());
    printf("%lld\n", score());
    return 0;
}
