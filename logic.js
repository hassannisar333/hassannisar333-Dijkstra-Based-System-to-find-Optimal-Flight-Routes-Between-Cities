// ==========================================
// SkyLink — DSA Logic
// Graph, MinHeap, BFS, DFS, Dijkstra
// Ported from backend.cpp
// ==========================================

const INF_DIST = 1e15;

// ── MinHeap (Custom, NO STL) ─────────────────
class MinHeap {
    constructor() { this.heap = []; }

    insert(dist, idx) {
        this.heap.push({ dist, idx });
        this._up(this.heap.length - 1);
    }

    extractMin() {
        if (this.heap.length === 0) return null;
        if (this.heap.length === 1) return this.heap.pop();
        const min = this.heap[0];
        this.heap[0] = this.heap.pop();
        this._down(0);
        return min;
    }

    isEmpty() { return this.heap.length === 0; }

    _up(i) {
        while (i > 0) {
            const p = Math.floor((i - 1) / 2);
            if (this.heap[i].dist < this.heap[p].dist) {
                [this.heap[i], this.heap[p]] = [this.heap[p], this.heap[i]];
                i = p;
            } else break;
        }
    }

    _down(i) {
        const n = this.heap.length;
        while (true) {
            let s = i, l = 2 * i + 1, r = 2 * i + 2;
            if (l < n && this.heap[l].dist < this.heap[s].dist) s = l;
            if (r < n && this.heap[r].dist < this.heap[s].dist) s = r;
            if (s === i) break;
            [this.heap[i], this.heap[s]] = [this.heap[s], this.heap[i]];
            i = s;
        }
    }
}

// ── Flight Graph ─────────────────────────────
class FlightGraph {
    constructor() {
        this.airports = [];
        this.adj = new Map();
    }

    addAirport(code, city, country) {
        const id = this.airports.length;
        this.airports.push({ id, code, city, country });
        this.adj.set(id, []);
        return id;
    }

    getIndex(code) {
        return this.airports.findIndex(a => a.code === code);
    }

    addFlight(fromCode, toCode, cost, hours, distance) {
        const u = this.getIndex(fromCode);
        const v = this.getIndex(toCode);
        if (u === -1 || v === -1) return;
        this.adj.get(u).push({ from: u, to: v, cost, hours, distance });
        this.adj.get(v).push({ from: v, to: u, cost, hours, distance });
    }

    // BFS
    bfs(startCode) {
        const start = this.getIndex(startCode);
        if (start === -1) return [];
        const visited = new Array(this.airports.length).fill(false);
        const level = new Array(this.airports.length).fill(0);
        const queue = [start];
        const result = [];
        visited[start] = true;
        while (queue.length > 0) {
            const u = queue.shift();
            result.push({ airport: this.airports[u], level: level[u] });
            for (const f of this.adj.get(u)) {
                if (!visited[f.to]) {
                    visited[f.to] = true;
                    level[f.to] = level[u] + 1;
                    queue.push(f.to);
                }
            }
        }
        return result;
    }

    // DFS
    dfs(startCode) {
        const start = this.getIndex(startCode);
        if (start === -1) return [];
        const visited = new Array(this.airports.length).fill(false);
        const stack = [start];
        const result = [];
        let order = 1;
        while (stack.length > 0) {
            const u = stack.pop();
            if (visited[u]) continue;
            visited[u] = true;
            result.push({ airport: this.airports[u], order: order++ });
            const neighbors = this.adj.get(u);
            for (let i = neighbors.length - 1; i >= 0; i--) {
                if (!visited[neighbors[i].to]) stack.push(neighbors[i].to);
            }
        }
        return result;
    }

    // Standard Dijkstra (for All-Distances view)
    dijkstra(srcCode, dstCode, metric) {
        const src = this.getIndex(srcCode);
        const dst = this.getIndex(dstCode);
        if (src === -1 || dst === -1) return null;
        if (src === dst) return { same: true };

        const V = this.airports.length;
        const dist = new Array(V).fill(INF_DIST);
        const parent = new Array(V).fill(-1);
        const visited = new Array(V).fill(false);
        dist[src] = 0;
        const heap = new MinHeap();
        heap.insert(0, src);

        while (!heap.isEmpty()) {
            const { idx: u } = heap.extractMin();
            if (visited[u]) continue;
            visited[u] = true;
            if (u === dst) break;
            for (const f of this.adj.get(u)) {
                const w = metric === 0 ? f.cost : metric === 1 ? f.hours : f.distance;
                if (!visited[f.to] && dist[u] + w < dist[f.to]) {
                    dist[f.to] = dist[u] + w;
                    parent[f.to] = u;
                    heap.insert(dist[f.to], f.to);
                }
            }
        }

        if (dist[dst] >= INF_DIST / 2) return { found: false };

        const path = [];
        let cur = dst;
        while (cur !== -1) { path.push(cur); cur = parent[cur]; }
        path.reverse();

        const legs = [];
        for (let i = 0; i < path.length - 1; i++) {
            const edge = this.adj.get(path[i]).find(f => f.to === path[i + 1]);
            legs.push({ from: this.airports[path[i]], to: this.airports[path[i + 1]], ...edge });
        }

        return {
            found: true,
            total: dist[dst],
            path: path.map(id => this.airports[id]),
            stops: path.length - 2,
            legs
        };
    }

    // ── Stepped Dijkstra (Generator for Visualization) ───
    *dijkstraStepped(srcCode, dstCode, metric) {
        const src = this.getIndex(srcCode);
        const dst = this.getIndex(dstCode);
        if (src === -1 || dst === -1) return;
        if (src === dst) { yield { type: 'SAME' }; return; }

        const V = this.airports.length;
        const dist = new Array(V).fill(INF_DIST);
        const parent = new Array(V).fill(-1);
        const visited = new Array(V).fill(false);
        dist[src] = 0;
        const heap = new MinHeap();
        heap.insert(0, src);

        const units = ['$', 'h', 'km'];
        const unit = units[metric];

        yield {
            type: 'INIT',
            msg: `Initializing Dijkstra: ${srcCode} → ${dstCode}`,
            dist: [...dist], heap: [...heap.heap]
        };

        while (!heap.isEmpty()) {
            const curr = heap.extractMin();
            const u = curr.idx;

            if (visited[u]) continue;
            visited[u] = true;

            yield {
                type: 'VISIT_NODE', node: u,
                msg: `Visiting ${this.airports[u].code} (distance: ${dist[u]}${unit})`,
                dist: [...dist], heap: [...heap.heap]
            };

            if (u === dst) {
                yield { type: 'REACHED_DST', msg: `✓ Destination ${dstCode} reached!` };
                break;
            }

            for (const f of this.adj.get(u)) {
                const v = f.to;
                const w = metric === 0 ? f.cost : metric === 1 ? f.hours : f.distance;

                yield {
                    type: 'EXPLORE_EDGE', u, v,
                    msg: `Checking ${this.airports[u].code} → ${this.airports[v].code} (weight: ${w}${unit})`
                };

                if (!visited[v] && dist[u] + w < dist[v]) {
                    const oldDist = dist[v] === INF_DIST ? '∞' : dist[v];
                    dist[v] = dist[u] + w;
                    parent[v] = u;
                    heap.insert(dist[v], v);

                    yield {
                        type: 'UPDATE_DIST', u, v,
                        msg: `Updated ${this.airports[v].code}: ${oldDist} → ${dist[v]}${unit}`,
                        dist: [...dist], heap: [...heap.heap]
                    };
                } else if (!visited[v]) {
                    yield {
                        type: 'DISCARD_EDGE', u, v,
                        msg: `Discarded ${this.airports[u].code}→${this.airports[v].code}: ${dist[u] + w}${unit} ≥ ${dist[v]}${unit}`
                    };
                }
            }
        }

        if (dist[dst] >= INF_DIST / 2) {
            yield { type: 'NO_PATH', msg: `✗ No route from ${srcCode} to ${dstCode}.` };
            return;
        }

        const path = [];
        let cur = dst;
        while (cur !== -1) { path.push(cur); cur = parent[cur]; }
        path.reverse();

        yield {
            type: 'FINISH',
            msg: `✓ Shortest Path: ${path.map(id => this.airports[id].code).join(' → ')} (${dist[dst]}${unit})`,
            path, total: dist[dst],
            pathNodes: path.map(id => this.airports[id])
        };
    }
}

// ── Build Default Graph ──────────────────────
const graph = new FlightGraph();
(function init() {
    graph.addAirport("KHI", "Karachi", "Pakistan");
    graph.addAirport("LHE", "Lahore", "Pakistan");
    graph.addAirport("ISB", "Islamabad", "Pakistan");
    graph.addAirport("DXB", "Dubai", "UAE");
    graph.addAirport("DOH", "Doha", "Qatar");
    graph.addAirport("RUH", "Riyadh", "Saudi Arabia");
    graph.addAirport("DEL", "Delhi", "India");
    graph.addAirport("BOM", "Mumbai", "India");
    graph.addAirport("LHR", "London", "UK");
    graph.addAirport("CDG", "Paris", "France");
    graph.addAirport("JFK", "New York", "USA");
    graph.addAirport("SIN", "Singapore", "Singapore");

    graph.addFlight("KHI", "LHE", 180, 1.5, 1200);
    graph.addFlight("KHI", "ISB", 220, 2.0, 1410);
    graph.addFlight("LHE", "ISB", 100, 0.8, 380);
    graph.addFlight("KHI", "DXB", 250, 2.5, 1540);
    graph.addFlight("KHI", "DOH", 300, 3.5, 2400);
    graph.addFlight("KHI", "RUH", 280, 3.0, 2120);
    graph.addFlight("LHE", "DXB", 310, 3.2, 2160);
    graph.addFlight("ISB", "DXB", 290, 3.0, 1980);
    graph.addFlight("DXB", "DOH", 120, 1.0, 340);
    graph.addFlight("DXB", "RUH", 150, 1.5, 860);
    graph.addFlight("DXB", "LHR", 650, 7.0, 5500);
    graph.addFlight("DOH", "LHR", 700, 7.5, 5700);
    graph.addFlight("DOH", "CDG", 680, 6.5, 5100);
    graph.addFlight("LHE", "DEL", 130, 1.5, 440);
    graph.addFlight("ISB", "DEL", 160, 1.8, 680);
    graph.addFlight("DXB", "DEL", 400, 3.5, 2200);
    graph.addFlight("DEL", "BOM", 180, 2.0, 1388);
    graph.addFlight("BOM", "DXB", 350, 3.0, 1939);
    graph.addFlight("BOM", "LHR", 800, 9.5, 7210);
    graph.addFlight("LHR", "CDG", 180, 1.2, 340);
    graph.addFlight("LHR", "JFK", 750, 7.0, 5540);
    graph.addFlight("CDG", "JFK", 780, 8.0, 5830);
    graph.addFlight("DXB", "SIN", 450, 7.0, 5840);
    graph.addFlight("BOM", "SIN", 420, 5.5, 4300);
    graph.addFlight("SIN", "JFK", 900, 18.0, 15321);
})();
