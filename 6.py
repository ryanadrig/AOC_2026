from collections import deque
import math
import re
import sys


def bfs(start: int, adj: dict[int, list[int]]) -> dict[int, int]:
    dist = {start: 0}
    queue = deque([start])
    while queue:
        cur = queue.popleft()
        nd = dist[cur] + 1
        for nxt in adj.get(cur, ()):
            if nxt not in dist:
                dist[nxt] = nd
                queue.append(nxt)
    return dist


def apply_d4(flipx: bool, rot: int, r: int, c: int) -> tuple[int, int]:
    x = -c if flipx else c
    y = r
    for _ in range(rot & 3):
        x, y = -y, x
    return x, y


def solve(raw_input: str, pin_targets: dict[int, tuple[int, int]], query_id: int = 2026) -> tuple[int, tuple[int, int] | None]:
    adj: dict[int, list[int]] = {}
    seen_edges: set[tuple[int, int]] = set()

    def add_node(node_id: int) -> None:
        if node_id not in adj:
            adj[node_id] = []

    def add_edge(u: int, v: int) -> None:
        if u == v:
            return
        add_node(u)
        add_node(v)
        edge = (u, v) if u < v else (v, u)
        if edge not in seen_edges:
            seen_edges.add(edge)
            adj[u].append(v)
            adj[v].append(u)

    for line in raw_input.splitlines():
        if "-" not in line:
            continue
        left, right = line.split("-", 1)
        left = left.strip()
        if not left:
            continue
        u = int(re.findall(r"-?\d+", left)[-1])
        add_node(u)
        for num_str in re.findall(r"-?\d+", right):
            add_edge(u, int(num_str))

    num_nodes = len(adj)
    side = math.isqrt(num_nodes)
    corners = [nid for nid, nbrs in adj.items() if len(nbrs) == 2]

    dists = [bfs(corner, adj) for corner in corners[:4]]
    d0 = dists[0]

    right_corner_idx = 1
    for i in range(1, len(dists)):
        if dists[i].get(corners[i]) is not None:
            pass
        if d0.get(corners[i]) == side - 1:
            right_corner_idx = i
            break
    d_right = dists[right_corner_idx]

    target_dist = side - 1
    center_id = -1
    coords: dict[int, tuple[int, int]] = {}

    for nid in adj:
        r = (d0[nid] + d_right[nid] - (side - 1)) // 2
        c = d0[nid] - r
        coords[nid] = (r, c)

        if all(d.get(nid) == target_dist for d in dists):
            center_id = nid

    pin_ids = list(pin_targets.keys())
    part2_coord: tuple[int, int] | None = None

    if all(pid in coords for pid in pin_ids) and query_id in coords:
        p0 = pin_ids[0]
        r0, c0 = coords[p0]
        tx0, ty0 = pin_targets[p0]

        for flipx in (False, True):
            for rot in range(4):
                shift_x = tx0 - apply_d4(flipx, rot, r0, c0)[0]
                shift_y = ty0 - apply_d4(flipx, rot, r0, c0)[1]

                matched = True
                for pid in pin_ids[1:]:
                    pr, pc = coords[pid]
                    rx, ry = apply_d4(flipx, rot, pr, pc)
                    if (rx + shift_x, ry + shift_y) != pin_targets[pid]:
                        matched = False
                        break

                if matched:
                    qr, qc = coords[query_id]
                    qx, qy = apply_d4(flipx, rot, qr, qc)
                    part2_coord = (qx + shift_x, qy + shift_y)
                    break
            if part2_coord is not None:
                break

    return center_id, part2_coord


def main() -> None:
    raw_input = sys.stdin.read()

    # Replace with the exact (X, Y) target coordinates for lights 1, 2, and 3 from your Part 2 prompt.
    pin_targets = {
        1: (47, 30),
        2: (29, 59),
        3: (56, 35),
    }

    part1, part2 = solve(raw_input, pin_targets, query_id=2026)
    print(f"Part 1: {part1}")
    if part2 is not None:
        print(f"Part 2: {part2[0]},{part2[1]}")
    else:
        print("Part 2: no matching symmetry found (check pin_targets)")


if __name__ == "__main__":
    main()
