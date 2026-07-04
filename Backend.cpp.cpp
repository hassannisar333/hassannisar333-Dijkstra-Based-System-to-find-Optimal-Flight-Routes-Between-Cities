/*
 * ============================================================
 *  PROJECT  : Airport Route Finder
 *  FILE     : airport_route_finder.cpp
 *  LANGUAGE : C++ (Single File)
 *
 *  DSA Concepts Covered:
 *   1. Graph         -> Adjacency List (vector of vectors)
 *   2. Custom MinHeap-> Array-based, NO STL priority_queue
 *   3. Dijkstra      -> Shortest Path using MinHeap
 *   4. BFS           -> Level-order traversal (queue)
 *   5. DFS           -> Depth-first traversal (stack/recursion)
 *   6. Path Recon.   -> parent[] array se rasta nikalna
 *   7. File Handling -> airports.txt read/write
 *   8. Interactive   -> Console menu system
 *
 *  Compile : g++ -O2 -o airport airport_route_finder.cpp
 *  Run     : ./airport
 *
 *  Viva Tips:
 *   - Dijkstra greedy hai: har step mein sabse kam wala lete hain
 *   - BFS shortest hops dhundta hai (unweighted)
 *   - DFS reachability check karta hai
 *   - MinHeap insert: O(log n), extractMin: O(log n)
 *   - Dijkstra total: O(E log V)
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <climits>
#include <algorithm>
#include <iomanip>
#include <queue>    // Sirf BFS ke liye STL queue use hogi
#include <stack>    // Sirf DFS ke liye STL stack use hogi

using namespace std;

// ============================================================
//  SECTION 1: CONSTANTS & GLOBAL SETTINGS
//  Yeh fixed values poore program mein use honge
// ============================================================

const int   MAX_AIRPORTS = 20;       // Max vertices graph mein
const int   MAX_HEAP     = 200;      // Max elements heap mein
const double INF_DIST    = 1e15;     // Infinity - koi rasta nahi
const string DATA_FILE   = "airports.txt"; // File handling ke liye

// ============================================================
//  SECTION 2: STRUCT DEFINITIONS
//  Data ko organize karne ke liye structures
// ============================================================

// ── Struct: Airport (Vertex) ──────────────────────────────
// Graph ka ek node - ek airport
struct Airport {
    int    id;          // Unique index (0,1,2...)
    string code;        // IATA code jaise "KHI", "LHR"
    string city;        // Sheher ka naam
    string country;     // Mulk ka naam
};

// ── Struct: Flight (Edge) ─────────────────────────────────
// Graph ka ek edge - do airports ke beech connection
struct Flight {
    int    from;        // Source airport index
    int    to;          // Destination airport index
    double cost;        // Ticket price (USD)
    double hours;       // Flight duration (ghante)
    int    distance;    // Faasla (km)
};

// ── Struct: HeapNode ──────────────────────────────────────
// Custom MinHeap mein store hone wala item
// Dijkstra ke liye: (distance, airport_index) pair
struct HeapNode {
    double dist;   // Abhi tak ka accumulated distance
    int    idx;    // Airport ka index

    // Default constructor
    HeapNode() : dist(0), idx(0) {}
    HeapNode(double d, int i) : dist(d), idx(i) {}
};

// ============================================================
//  SECTION 3: CUSTOM MIN-HEAP (NO STL priority_queue)
//
//  MinHeap kya hai?
//  - Ek complete binary tree jo array mein store hota hai
//  - Parent hamesha apne children se CHOTA hota hai
//  - Root (index 0) hamesha sabse CHOTA element hota hai
//
//  Array mein relations:
//  - Parent of i  -> (i-1)/2
//  - Left child   -> 2*i + 1
//  - Right child  -> 2*i + 2
//
//  Dijkstra isko use karta hai "sabse kam distance wala
//  airport pehle process karo" ke liye
// ============================================================

class MinHeap {
private:
    HeapNode arr[MAX_HEAP];  // Array mein heap store hoti hai
    int      size;           // Abhi kitne elements hain

    // ── heapifyUp: Nayi insert ke baad upar bubble karo ──
    // Jab naya element add hota hai, woh end mein jaata hai
    // Phir jab tak parent se chota hai, upar swap karta hai
    void heapifyUp(int i) {
        // Jab tak root na pahunche aur parent se chota ho
        while (i > 0) {
            int parent = (i - 1) / 2;   // Parent ka index

            if (arr[i].dist < arr[parent].dist) {
                // Parent se chota hai to swap karo
                swap(arr[i], arr[parent]);
                i = parent;  // Upar jao
            } else {
                break;  // Sahi jagah mila, ruk jao
            }
        }
    }

    // ── heapifyDown: Extract ke baad neeche sink karo ──
    // Jab root nikalta hai, last element root par aata hai
    // Phir jab tak children se bada hai, neeche swap karta hai
    void heapifyDown(int i) {
        while (true) {
            int smallest = i;       // Assume current sabse chota
            int left  = 2 * i + 1; // Left child
            int right = 2 * i + 2; // Right child

            // Left child agar chota ho
            if (left < size && arr[left].dist < arr[smallest].dist)
                smallest = left;

            // Right child agar usse bhi chota ho
            if (right < size && arr[right].dist < arr[smallest].dist)
                smallest = right;

            // Agar current hi sabse chota hai to ruk jao
            if (smallest == i) break;

            // Warna swap karke neeche jao
            swap(arr[i], arr[smallest]);
            i = smallest;
        }
    }

public:
    // Constructor: khali heap
    MinHeap() : size(0) {}

    // ── isEmpty: Check karo khali hai ya nahi ──
    bool isEmpty() const { return size == 0; }

    // ── getSize: Kitne elements hain ──
    int getSize() const { return size; }

    // ── insert: Naya element daalo - O(log n) ──
    // Pehle end mein daalo, phir heapifyUp se sahi jagah lao
    void insert(double dist, int idx) {
        if (size >= MAX_HEAP) {
            cout << "[HEAP ERROR] Heap bhar gayi!\n";
            return;
        }
        arr[size] = HeapNode(dist, idx);  // End mein daalo
        heapifyUp(size);                  // Sahi jagah lao
        size++;
    }

    // ── extractMin: Sabse chota nikalo - O(log n) ──
    // Root (minimum) nikalo, last ko root par rakho,
    // phir heapifyDown se sahi jagah par lao
    HeapNode extractMin() {
        if (isEmpty()) {
            cout << "[HEAP ERROR] Heap khali hai!\n";
            return HeapNode(INF_DIST, -1);
        }

        HeapNode minNode = arr[0];     // Root = minimum
        arr[0] = arr[size - 1];       // Last ko root par rakho
        size--;                        // Size kam karo
        if (size > 0) heapifyDown(0); // Sahi jagah par lao

        return minNode;
    }

    // ── peek: Sirf dekho, nikalo nahi - O(1) ──
    HeapNode peek() const { return arr[0]; }
};

// ============================================================
//  SECTION 4: FLIGHT GRAPH CLASS
//
//  Graph representation: Adjacency List
//  Kyun Adjacency List?
//  - Sparse graph ke liye efficient (airports mein flights kam hain)
//  - Space: O(V + E)
//  - Edge traversal: O(degree of vertex)
// ============================================================

class FlightGraph {
public:
    int     V;                         // Total airports (vertices)
    Airport airports[MAX_AIRPORTS];    // Vertex array
    vector<Flight> adj[MAX_AIRPORTS];  // Adjacency list

    // Constructor
    FlightGraph() : V(0) {}

    // ── addAirport: Nayi vertex add karo ──────────────────
    int addAirport(const string& code, const string& city,
                   const string& country) {
        if (V >= MAX_AIRPORTS) {
            cout << "[ERROR] Zyada airports nahi add ho sakte!\n";
            return -1;
        }
        // Agar pehle se exist karta hai to wahi index do
        for (int i = 0; i < V; i++)
            if (airports[i].code == code) return i;

        // Naya airport add karo
        airports[V] = {V, code, city, country};
        return V++;
    }

    // ── getIndex: Code se index nikalo ────────────────────
    int getIndex(const string& code) const {
        for (int i = 0; i < V; i++)
            if (airports[i].code == code) return i;
        return -1; // Nahi mila
    }

    // ── addFlight: Nayi edge add karo (bidirectional) ─────
    void addFlight(const string& from, const string& to,
                   double cost, double hours, int dist) {
        int u = getIndex(from);
        int v = getIndex(to);
        if (u == -1 || v == -1) {
            cout << "[ERROR] Airport code galat hai: "
                 << from << " ya " << to << "\n";
            return;
        }
        // Dono taraf edge add karo
        adj[u].push_back({u, v, cost, hours, dist});
        adj[v].push_back({v, u, cost, hours, dist});
    }

    // ── printGraph: Adjacency list print karo ─────────────
    void printGraph() const {
        cout << "\n╔══════════════════════════════════════════╗\n";
        cout << "║         FLIGHT NETWORK (ADJ LIST)        ║\n";
        cout << "╚══════════════════════════════════════════╝\n";
        for (int i = 0; i < V; i++) {
            cout << "  [" << airports[i].code << "] "
                 << left << setw(12) << airports[i].city << " --> ";
            for (const Flight& f : adj[i]) {
                cout << airports[f.to].code
                     << "($" << (int)f.cost << ") ";
            }
            cout << "\n";
        }
    }

    // ==========================================================
    //  SECTION 5: BFS - Breadth First Search
    //
    //  BFS kya karta hai?
    //  - Source se level by level explore karta hai
    //  - Queue use karta hai (FIFO)
    //  - Shortest PATH in terms of HOPS (unweighted)
    //  - Sab reachable airports dhundta hai
    //
    //  Steps:
    //  1. Source ko queue mein daalo, visited mark karo
    //  2. Queue se nikalo, uske neighbors dekho
    //  3. Jo visited nahi unhe queue mein daalo
    //  4. Jab tak queue khali nahi
    //
    //  Time : O(V + E)
    //  Space: O(V)
    // ==========================================================

    void BFS(const string& startCode) const {
        int start = getIndex(startCode);
        if (start == -1) { cout << "Airport nahi mila!\n"; return; }

        bool visited[MAX_AIRPORTS] = {false}; // Visited array
        int  level[MAX_AIRPORTS]   = {0};     // Kitni hops par hai
        queue<int> q;                          // STL queue (FIFO)

        // Step 1: Source ko queue mein daalo
        visited[start] = true;
        q.push(start);

        cout << "\n╔══════════════════════════════════════════╗\n";
        cout << "║  BFS Traversal from: " << startCode
             << setw(19) << "║\n";
        cout << "╠══════════════════════════════════════════╣\n";
        cout << "  Level  Airport   City\n";
        cout << "  " << string(38, '-') << "\n";

        // Step 2-4: Jab tak queue khali nahi
        while (!q.empty()) {
            int u = q.front();  // Queue se nikalo (FIFO)
            q.pop();

            cout << "  [" << level[u] << "]     "
                 << left << setw(6) << airports[u].code
                 << "    " << airports[u].city << "\n";

            // Sab neighbors check karo
            for (const Flight& f : adj[u]) {
                int v = f.to;
                if (!visited[v]) {        // Agar nahi gaye
                    visited[v] = true;    // Mark karo
                    level[v]   = level[u] + 1; // Ek level aage
                    q.push(v);            // Queue mein daalo
                }
            }
        }

        // Jo airports nahi milein woh unreachable hain
        cout << "\n  Unreachable airports:\n";
        bool anyUnreachable = false;
        for (int i = 0; i < V; i++) {
            if (!visited[i]) {
                cout << "  - " << airports[i].code
                     << " (" << airports[i].city << ")\n";
                anyUnreachable = true;
            }
        }
        if (!anyUnreachable) cout << "  None - sab reachable hain!\n";
    }

    // ==========================================================
    //  SECTION 6: DFS - Depth First Search
    //
    //  DFS kya karta hai?
    //  - Ek path pe jitna ho sake utna deep jaata hai
    //  - Stack use karta hai (LIFO) ya recursion
    //  - Connected components dhundne ke liye useful
    //  - Cycle detection mein kaam aata hai
    //
    //  Steps:
    //  1. Source ko stack mein daalo
    //  2. Stack se nikalo, visited mark karo
    //  3. Uske unvisited neighbors stack mein daalo
    //  4. Jab tak stack khali nahi
    //
    //  Time : O(V + E)
    //  Space: O(V)
    // ==========================================================

    void DFS(const string& startCode) const {
        int start = getIndex(startCode);
        if (start == -1) { cout << "Airport nahi mila!\n"; return; }

        bool visited[MAX_AIRPORTS] = {false};
        stack<int> s;                          // STL stack (LIFO)

        cout << "\n╔══════════════════════════════════════════╗\n";
        cout << "║  DFS Traversal from: " << startCode
             << setw(19) << "║\n";
        cout << "╠══════════════════════════════════════════╣\n";
        cout << "  Order  Airport   City\n";
        cout << "  " << string(38, '-') << "\n";

        // Step 1: Source ko stack mein daalo
        s.push(start);
        int order = 1;

        // Step 2-4: Jab tak stack khali nahi
        while (!s.empty()) {
            int u = s.top();  // Stack se nikalo (LIFO)
            s.pop();

            // Agar pehle se visited hai to skip karo
            if (visited[u]) continue;

            visited[u] = true;  // Mark karo
            cout << "  (" << order++ << ")     "
                 << left << setw(6) << airports[u].code
                 << "    " << airports[u].city << "\n";

            // Neighbors ko ulte order mein daalo
            // (taake pehla neighbor pehle process ho)
            for (int i = (int)adj[u].size() - 1; i >= 0; i--) {
                int v = adj[u][i].to;
                if (!visited[v]) s.push(v);
            }
        }

        // Connectivity check
        int count = 0;
        for (int i = 0; i < V; i++) if (visited[i]) count++;
        cout << "\n  Visited: " << count << "/" << V << " airports\n";
        if (count == V)
            cout << "  Graph fully connected hai!\n";
        else
            cout << "  Graph disconnected hai - "
                 << (V - count) << " airports isolated hain\n";
    }

    // ==========================================================
    //  SECTION 7: DIJKSTRA'S ALGORITHM
    //
    //  Dijkstra kya karta hai?
    //  - Single Source Shortest Path (SSSP)
    //  - Weighted graph mein kam se kam cost/time wala rasta
    //  - Greedy approach: har step mein minimum choose karo
    //  - CUSTOM MinHeap use karta hai (STL nahi)
    //
    //  Steps (aapke pseudocode se exactly):
    //  1. dist[src] = 0, baaki sab = INF
    //  2. MinHeap mein (0, src) daalo
    //  3. Jab tak heap khali nahi:
    //     a. extract_min(heap) -> u
    //     b. Har neighbor v ke liye: Relax(u,v,w)
    //  4. parent[] se path reconstruct karo
    //
    //  Time : O(E log V)
    //  Space: O(V)
    //
    //  metric: 0 = cost (USD), 1 = time (hours), 2 = distance (km)
    // ==========================================================

    void dijkstra(const string& srcCode, const string& dstCode,
                  int metric) const {

        int src = getIndex(srcCode);
        int dst = getIndex(dstCode);

        if (src == -1 || dst == -1) {
            cout << "[ERROR] Airport code galat hai!\n"; return;
        }
        if (src == dst) {
            cout << "[INFO] Source aur destination ek hi hai!\n"; return;
        }

        // ── Step 1: Initialization ──────────────────────────
        double dist[MAX_AIRPORTS];   // Shortest distances
        int    parent[MAX_AIRPORTS]; // Path trace ke liye
        bool   visited[MAX_AIRPORTS];// Processed nodes

        for (int i = 0; i < V; i++) {
            dist[i]    = INF_DIST;  // Sab ko infinity se shuru
            parent[i]  = -1;        // Koi parent nahi abhi
            visited[i] = false;     // Koi process nahi hua
        }

        // Source ka distance zero
        dist[src] = 0.0;

        // ── Step 2: Custom MinHeap banao ─────────────────────
        MinHeap heap;
        heap.insert(0.0, src);  // (distance=0, airport=src)

        // ── Step 3: Main Dijkstra Loop ───────────────────────
        // Jab tak heap mein koi element hai
        while (!heap.isEmpty()) {

            // extract_min: sabse kam distance wala nikalo
            HeapNode curr = heap.extractMin();
            int    u = curr.idx;
            double d = curr.dist;

            // Agar already process ho chuka hai to skip karo
            // (heap mein stale copies ho sakti hain)
            if (visited[u]) continue;
            visited[u] = true;

            // Agar destination mil gaya to ruk jao
            // (optimization - zarori nahi but fast hai)
            if (u == dst) break;

            // ── Relax: Har neighbor v ke liye ────────────────
            for (const Flight& f : adj[u]) {
                int v = f.to;

                // Is edge ka weight metric ke hisaab se
                double w = (metric == 0) ? f.cost
                         : (metric == 1) ? f.hours
                                         : (double)f.distance;

                // RELAX condition: nayi distance kam hai?
                // dist[u] + w < dist[v]  =>  update karo
                if (!visited[v] && dist[u] + w < dist[v]) {
                    dist[v]   = dist[u] + w;  // Distance update
                    parent[v] = u;             // Parent yaad rakho
                    heap.insert(dist[v], v);   // Heap mein daalo
                }
            }
        }

        // ── Step 4: Result Print Karo ────────────────────────
        string units[]  = {"USD",  "hours", "km"};
        string labels[] = {"Cost", "Time",  "Distance"};

        cout << "\n╔══════════════════════════════════════════╗\n";
        cout << "║     DIJKSTRA SHORTEST PATH RESULT        ║\n";
        cout << "╠══════════════════════════════════════════╣\n";
        cout << "  From    : " << srcCode << " (" << airports[src].city << ")\n";
        cout << "  To      : " << dstCode << " (" << airports[dst].city << ")\n";
        cout << "  Metric  : Minimum " << labels[metric] << "\n";
        cout << "  ----------------------------------------\n";

        if (dist[dst] >= INF_DIST / 2) {
            cout << "  RESULT  : Koi rasta nahi mila!\n";
            cout << "╚══════════════════════════════════════════╝\n";
            return;
        }

        // ── Path Reconstruction ──────────────────────────────
        // parent[] array ko peeche se trace karo
        // dst se src ki taraf chalte hain, phir reverse karo
        vector<int> path;
        int cur = dst;
        while (cur != -1) {
            path.push_back(cur);
            cur = parent[cur];
        }
        reverse(path.begin(), path.end()); // Ulta karo

        // Route print karo
        cout << "  Route   : ";
        for (size_t i = 0; i < path.size(); i++) {
            cout << airports[path[i]].code;
            if (i + 1 < path.size()) cout << " --> ";
        }
        cout << "\n";

        // Stops count
        int stops = (int)path.size() - 2;
        cout << "  Stops   : " << max(0, stops)
             << (stops <= 0 ? " (Direct Flight)" : "") << "\n";

        // Total value
        cout << fixed << setprecision(metric == 0 ? 0 : 1);
        cout << "  Total   : " << dist[dst]
             << " " << units[metric] << "\n";

        // Har leg ki detail
        cout << "  ----------------------------------------\n";
        cout << "  Leg Details:\n";
        for (size_t i = 0; i + 1 < path.size(); i++) {
            int a = path[i], b = path[i + 1];
            // Is edge ka data nikalo
            for (const Flight& f : adj[a]) {
                if (f.to == b) {
                    cout << "    " << airports[a].code << " -> "
                         << airports[b].code
                         << "  $" << (int)f.cost
                         << "  " << f.hours << "hrs"
                         << "  " << f.distance << "km\n";
                    break;
                }
            }
        }
        cout << "  ----------------------------------------\n";
        cout << "  Algorithm: Dijkstra + Custom MinHeap\n";
        cout << "  Complexity: O(E log V)\n";
        cout << "╚══════════════════════════════════════════╝\n";
    }

    // ── Sab airports ki distances print karo ─────────────
    void printAllDistances(const string& srcCode, int metric) const {
        int src = getIndex(srcCode);
        if (src == -1) { cout << "Airport nahi mila!\n"; return; }

        // Dijkstra internally chalao (sirf dist ke liye)
        double dist[MAX_AIRPORTS];
        int    parent[MAX_AIRPORTS];
        bool   visited[MAX_AIRPORTS];
        for (int i = 0; i < V; i++) {
            dist[i] = INF_DIST; parent[i] = -1; visited[i] = false;
        }
        dist[src] = 0.0;
        MinHeap heap;
        heap.insert(0.0, src);

        string units[]  = {"USD",  "hrs", "km"};
        string labels[] = {"Cost", "Time","Dist"};

        while (!heap.isEmpty()) {
            HeapNode curr = heap.extractMin();
            int u = curr.idx;
            if (visited[u]) continue;
            visited[u] = true;
            for (const Flight& f : adj[u]) {
                double w = (metric==0)?f.cost:(metric==1)?f.hours:f.distance;
                if (!visited[f.to] && dist[u]+w < dist[f.to]) {
                    dist[f.to]   = dist[u] + w;
                    parent[f.to] = u;
                    heap.insert(dist[f.to], f.to);
                }
            }
        }

        cout << "\n  All distances from " << srcCode
             << " [" << labels[metric] << " in " << units[metric] << "]\n";
        cout << "  " << string(50, '-') << "\n";
        cout << left << setw(6)  << "  Code"
             << setw(14) << "City"
             << setw(10) << labels[metric]
             << "Path\n";
        cout << "  " << string(50, '-') << "\n";

        for (int i = 0; i < V; i++) {
            if (i == src) continue;
            cout << "  " << left << setw(6) << airports[i].code
                 << setw(14) << airports[i].city;
            if (dist[i] >= INF_DIST/2) {
                cout << setw(10) << "N/A" << "No route\n";
            } else {
                cout << fixed << setprecision(metric==0?0:1);
                cout << setw(10) << dist[i];
                // Path print karo
                vector<int> path;
                int cur = i;
                while (cur != -1) { path.push_back(cur); cur = parent[cur]; }
                reverse(path.begin(), path.end());
                for (size_t j = 0; j < path.size(); j++) {
                    cout << airports[path[j]].code;
                    if (j+1 < path.size()) cout << "->";
                }
                cout << "\n";
            }
        }
    }

    // ==========================================================
    //  SECTION 8: FILE HANDLING
    //  Data ko file mein save karo aur load karo
    //  Format: airports.txt
    // ==========================================================

    // ── saveToFile: Data file mein likhna ─────────────────
    bool saveToFile(const string& filename) const {
        ofstream file(filename);
        if (!file.is_open()) {
            cout << "[FILE ERROR] File nahi khul saki: " << filename << "\n";
            return false;
        }

        // Airport data likhna
        file << "AIRPORTS " << V << "\n";
        for (int i = 0; i < V; i++) {
            file << airports[i].code << " "
                 << airports[i].city << " "
                 << airports[i].country << "\n";
        }

        // Flight data likhna
        // Duplicate avoid karne ke liye sirf u < v wali edges likhte hain
        int edgeCount = 0;
        for (int i = 0; i < V; i++)
            for (const Flight& f : adj[i])
                if (f.from < f.to) edgeCount++;

        file << "FLIGHTS " << edgeCount << "\n";
        for (int i = 0; i < V; i++) {
            for (const Flight& f : adj[i]) {
                if (f.from < f.to) {
                    file << airports[f.from].code << " "
                         << airports[f.to].code   << " "
                         << f.cost    << " "
                         << f.hours   << " "
                         << f.distance << "\n";
                }
            }
        }

        file.close();
        cout << "[FILE] Data saved: " << filename << "\n";
        cout << "       " << V << " airports, "
             << edgeCount << " routes likhe gaye\n";
        return true;
    }

    // ── loadFromFile: File se data padhna ─────────────────
    bool loadFromFile(const string& filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            cout << "[FILE] File nahi mili: " << filename
                 << " - Default data use karega\n";
            return false;
        }

        // Pehle clear karo
        V = 0;
        for (int i = 0; i < MAX_AIRPORTS; i++) adj[i].clear();

        string tag;
        int count;

        // Airports padhna
        file >> tag >> count;
        for (int i = 0; i < count; i++) {
            string code, city, country;
            file >> code >> city >> country;
            addAirport(code, city, country);
        }

        // Flights padhna
        file >> tag >> count;
        for (int i = 0; i < count; i++) {
            string from, to;
            double cost, hours;
            int dist;
            file >> from >> to >> cost >> hours >> dist;
            addFlight(from, to, cost, hours, dist);
        }

        file.close();
        cout << "[FILE] Data loaded: " << filename << "\n";
        cout << "       " << V << " airports, "
             << count << " routes padhe gaye\n";
        return true;
    }
};

// ============================================================
//  SECTION 9: HELPER FUNCTIONS
//  Menu aur UI ke liye utility functions
// ============================================================

// ── Line print karo ───────────────────────────────────────
void printLine(char c = '=', int n = 46) {
    cout << "  " << string(n, c) << "\n";
}

// ── Header print karo ─────────────────────────────────────
void printHeader() {
    cout << "\n";
    printLine('=');
    cout << "  ✈   AIRPORT ROUTE FINDER  ✈\n";
    cout << "      DSA Project - C++ Single File\n";
    printLine('=');
    cout << "  DSA: Graph | MinHeap | BFS | DFS | Dijkstra\n";
    printLine('-');
}

// ── Menu print karo ───────────────────────────────────────
void printMenu() {
    cout << "\n";
    printLine('-');
    cout << "  MAIN MENU\n";
    printLine('-');
    cout << "  1. Airports list dekho\n";
    cout << "  2. Flight network (Adjacency List)\n";
    cout << "  3. BFS  - Breadth First Search\n";
    cout << "  4. DFS  - Depth First Search\n";
    cout << "  5. Dijkstra - Sabse Sasta Route\n";
    cout << "  6. Dijkstra - Sabse Tez Route\n";
    cout << "  7. Dijkstra - Sabse Kam Faasla\n";
    cout << "  8. Sab distances ek jagah dekho\n";
    cout << "  9. File mein save karo\n";
    cout << " 10. File se load karo\n";
    cout << "  0. Exit\n";
    printLine('-');
    cout << "  Choice enter karo: ";
}

// ── Airports list print karo ──────────────────────────────
void listAirports(const FlightGraph& g) {
    cout << "\n";
    printLine('-');
    cout << "  AIRPORTS LIST (" << g.V << " total)\n";
    printLine('-');
    cout << left << setw(6)  << "  ID"
         << setw(8)  << "Code"
         << setw(14) << "City"
         << "Country\n";
    printLine('-');
    for (int i = 0; i < g.V; i++) {
        cout << "  [" << g.airports[i].id << "]  "
             << left << setw(8)  << g.airports[i].code
             << setw(14) << g.airports[i].city
             << g.airports[i].country << "\n";
    }
}

// ── Airport code input lo ─────────────────────────────────
string getAirportCode(const string& prompt) {
    string code;
    cout << "  " << prompt;
    cin >> code;
    // Uppercase mein convert karo
    for (char& c : code) c = toupper(c);
    return code;
}

// ============================================================
//  SECTION 10: DEFAULT DATA SETUP
//  Default airports aur flights jo program shuru mein load hon
// ============================================================

void setupDefaultData(FlightGraph& g) {
    // ── Pakistan ──
    g.addAirport("KHI", "Karachi",   "Pakistan");
    g.addAirport("LHE", "Lahore",    "Pakistan");
    g.addAirport("ISB", "Islamabad", "Pakistan");

    // ── Middle East ──
    g.addAirport("DXB", "Dubai",     "UAE");
    g.addAirport("DOH", "Doha",      "Qatar");
    g.addAirport("RUH", "Riyadh",    "Saudi");

    // ── South Asia ──
    g.addAirport("DEL", "Delhi",     "India");
    g.addAirport("BOM", "Mumbai",    "India");

    // ── Europe ──
    g.addAirport("LHR", "London",    "UK");
    g.addAirport("CDG", "Paris",     "France");

    // ── Americas ──
    g.addAirport("JFK", "New_York",  "USA");

    // ── Asia-Pacific ──
    g.addAirport("SIN", "Singapore", "Singapore");

    // ── Flights: (from, to, cost$, hours, km) ──
    // Pakistan internal
    g.addFlight("KHI","LHE",  180,  1.5, 1200);
    g.addFlight("KHI","ISB",  220,  2.0, 1410);
    g.addFlight("LHE","ISB",  100,  0.8,  380);

    // Pakistan <-> Middle East
    g.addFlight("KHI","DXB",  250,  2.5, 1540);
    g.addFlight("KHI","DOH",  300,  3.5, 2400);
    g.addFlight("KHI","RUH",  280,  3.0, 2120);
    g.addFlight("LHE","DXB",  310,  3.2, 2160);
    g.addFlight("ISB","DXB",  290,  3.0, 1980);

    // Middle East connections
    g.addFlight("DXB","DOH",  120,  1.0,  340);
    g.addFlight("DXB","RUH",  150,  1.5,  860);
    g.addFlight("DXB","LHR",  650,  7.0, 5500);
    g.addFlight("DOH","LHR",  700,  7.5, 5700);
    g.addFlight("DOH","CDG",  680,  6.5, 5100);

    // South Asia
    g.addFlight("LHE","DEL",  130,  1.5,  440);
    g.addFlight("ISB","DEL",  160,  1.8,  680);
    g.addFlight("DXB","DEL",  400,  3.5, 2200);
    g.addFlight("DEL","BOM",  180,  2.0, 1388);
    g.addFlight("BOM","DXB",  350,  3.0, 1939);
    g.addFlight("BOM","LHR",  800,  9.5, 7210);

    // Europe
    g.addFlight("LHR","CDG",  180,  1.2,  340);
    g.addFlight("LHR","JFK",  750,  7.0, 5540);
    g.addFlight("CDG","JFK",  780,  8.0, 5830);

    // Asia Pacific
    g.addFlight("DXB","SIN",  450,  7.0, 5840);
    g.addFlight("BOM","SIN",  420,  5.5, 4300);
    g.addFlight("SIN","JFK",  900, 18.0,15321);
}

// ============================================================
//  SECTION 11: MAIN FUNCTION - Interactive Menu Loop
// ============================================================

int main() {

    FlightGraph graph;

    // Pehle file se load karne ki koshish karo
    // Agar file nahi hai to default data use karo
    if (!graph.loadFromFile(DATA_FILE)) {
        cout << "[INIT] Default airport network setup ho raha hai...\n";
        setupDefaultData(graph);
    }

    printHeader();
    cout << "  " << graph.V << " airports loaded hain.\n";

    int choice;

    // ── Main Interactive Loop ──────────────────────────────
    do {
        printMenu();
        cin >> choice;

        switch (choice) {

            // ── Option 1: Airports list ──
            case 1:
                listAirports(graph);
                break;

            // ── Option 2: Graph structure ──
            case 2:
                graph.printGraph();
                break;

            // ── Option 3: BFS ──
            case 3: {
                listAirports(graph);
                string src = getAirportCode("BFS start airport code: ");
                graph.BFS(src);
                break;
            }

            // ── Option 4: DFS ──
            case 4: {
                listAirports(graph);
                string src = getAirportCode("DFS start airport code: ");
                graph.DFS(src);
                break;
            }

            // ── Option 5: Dijkstra (cost) ──
            case 5: {
                listAirports(graph);
                string src = getAirportCode("From airport code: ");
                string dst = getAirportCode("To airport code  : ");
                graph.dijkstra(src, dst, 0); // 0 = cost
                break;
            }

            // ── Option 6: Dijkstra (time) ──
            case 6: {
                listAirports(graph);
                string src = getAirportCode("From airport code: ");
                string dst = getAirportCode("To airport code  : ");
                graph.dijkstra(src, dst, 1); // 1 = time
                break;
            }

            // ── Option 7: Dijkstra (distance) ──
            case 7: {
                listAirports(graph);
                string src = getAirportCode("From airport code: ");
                string dst = getAirportCode("To airport code  : ");
                graph.dijkstra(src, dst, 2); // 2 = distance
                break;
            }

            // ── Option 8: All distances table ──
            case 8: {
                listAirports(graph);
                string src = getAirportCode("Source airport code: ");
                cout << "  Metric: 0=Cost  1=Time  2=Distance: ";
                int m; cin >> m;
                if (m < 0 || m > 2) m = 0;
                graph.printAllDistances(src, m);
                break;
            }

            // ── Option 9: Save to file ──
            case 9:
                graph.saveToFile(DATA_FILE);
                break;

            // ── Option 10: Load from file ──
            case 10:
                graph.loadFromFile(DATA_FILE);
                break;

            // ── Option 0: Exit ──
            case 0:
                cout << "\n  Shukriya! Program band ho raha hai. ✈\n\n";
                break;

            default:
                cout << "  [ERROR] Galat choice! 0-10 mein se choose karo.\n";
        }

    } while (choice != 0);

    return 0;
}

// ============================================================
//  END OF FILE
//  Total DSA Concepts:
//  [1] Adjacency List Graph    - O(V+E) space
//  [2] Custom MinHeap (array)  - insert/extract O(log n)
//  [3] BFS (queue, FIFO)       - O(V+E)
//  [4] DFS (stack, LIFO)       - O(V+E)
//  [5] Dijkstra SSSP (greedy)  - O(E log V)
//  [6] Path Reconstruction     - O(V) parent array trace
//  [7] File Read/Write         - ifstream/ofstream
//  [8] Interactive Menu        - do-while loop
// ============================================================