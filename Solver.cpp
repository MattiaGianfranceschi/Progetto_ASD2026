#include "Solver.h"

#include <algorithm>
#include <functional>
#include <queue>
#include <utility>
#include <limits>

namespace {

constexpr std::uint64_t kMaxCount = std::numeric_limits<std::uint64_t>::max();

std::uint64_t saturatingAdd(std::uint64_t a, std::uint64_t b, bool& overflow) {
    if (a > kMaxCount - b) {
        overflow = true;
        return kMaxCount;
    }
    return a + b;
}

}  // namespace

MinimaxResult Solver::solve(ASN source, ASN target, CountVersion version) const {
    MinimaxResult result;  // status predefinito: NoPath
    result.source = source;
    result.target = target;

    const bool wantClassic = (version != CountVersion::MinLength);
    const bool wantMinLength = (version != CountVersion::Classic);

    if (source == 0 || target == 0) {
        result.status = SolveStatus::InvalidASN;
        return result;
    } //InvalidASN

    if (graph_.numNodes() == 0) {
        result.status = SolveStatus::EmptyGraph;
        return result;
    } //EmptyGraph

    NodeId s = 0, t = 0;
    if (!graph_.findNode(source, s) || !graph_.findNode(target, t)) {
        result.status = SolveStatus::NodeNotFound;
        return result;
    } //NodeNotFound

    if (s == t) {  // costo 0, un solo cammino (quello di un solo nodo)
        result.status = SolveStatus::Ok;
        result.weight = 0;
        result.path.push_back(source);
        if (wantClassic) {
            result.classicComputed = true;
            result.classicCount = 1;
        }
        if (wantMinLength) {
            result.minLengthComputed = true;
            result.minLength = 1;
            result.minLengthCount = 1;
            result.minLengthPath.push_back(source);
        }
        return result;
    }

    const std::size_t n = graph_.numNodes();
    std::vector<Weight> dist(n, 0);
    std::vector<NodeId> parent(n, 0);
    std::vector<char> reached(n, 0);
    std::vector<char> settled(n, 0);

    std::vector<std::uint64_t> count;
    std::vector<char> saturated;
    if (wantClassic) {
        count.assign(n, 0);
        saturated.assign(n, 0);
        count[s] = 1;
    }

    using QueueItem = std::pair<Weight, NodeId>;
    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> queue;
    
    reached[s] = 1;
    dist[s] = 0;
    parent[s] = s;
    queue.push(QueueItem(0, s));

    while (!queue.empty()) {
        const NodeId u = queue.top().second;
        queue.pop();
        if (settled[u]) continue;
        settled[u] = 1;
        ++result.nodesSettled;
        if (u == t) break;

        for (const Edge& e : graph_.neighbors(u)) {
            ++result.edgesExamined;
            const NodeId v = e.to;
            if (settled[v]) continue;

            const Weight candidate = std::max(dist[u], e.weight);

            if (!reached[v] || candidate < dist[v]) {
                reached[v] = 1;
                dist[v] = candidate;
                parent[v] = u;
                if (wantClassic) {
                    count[v] = count[u];
                    saturated[v] = saturated[u];
                }
                queue.push(QueueItem(candidate, v));
            } else if(wantClassic && candidate == dist[v]){
                bool overflow = false;
                count[v] = saturatingAdd(count[v], count[u], overflow);
                saturated[v] = (saturated[v] || saturated[u] || overflow) ? 1 : 0;
            }
        }
    }

    if (!settled[t]) {
        result.status = SolveStatus::NoPath;
        return result;
    }

    result.status = SolveStatus::Ok;
    result.weight = dist[t];

    std::vector<NodeId> chain;
    for (NodeId v = t; v != s; v = parent[v]) chain.push_back(v);
    chain.push_back(s);
    std::reverse(chain.begin(), chain.end());

    result.path.reserve(chain.size());
    for (NodeId id : chain) result.path.push_back(graph_.asnOf(id));
    
    if (wantClassic) {
        result.classicComputed = true;
        result.classicCount = count[t];
        result.classicCountSaturated = saturated[t] != 0;
    }

    if (wantMinLength) countMinLength(s, t, result.weight, result);

    return result;

}

void Solver::countMinLength(NodeId s, NodeId t, Weight limit, MinimaxResult& result) const {
    const std::size_t n = graph_.numNodes();
    std::vector<std::size_t> level(n, 0);      // numero di archi da s
    std::vector<std::uint64_t> ways(n, 0);     // cammini piu' corti verso il nodo
    std::vector<NodeId> parent(n, 0);
    std::vector<char> visited(n, 0);
    std::vector<char> saturated(n, 0);

    std::vector<NodeId> queue;  // coda FIFO: vettore con indice di testa
    visited[s] = 1;
    ways[s] = 1;
    parent[s] = s;
    queue.push_back(s);

    for (std::size_t head = 0; head < queue.size(); ++head) {
        const NodeId u = queue[head];
        ++result.bfsNodesVisited;
        if (u == t) break;

        for (const Edge& e : graph_.neighbors(u)) {
            ++result.bfsEdgesExamined;
            if (e.weight > limit) continue;  // fuori dal sottografo minimax
            const NodeId v = e.to;

            if (!visited[v]) {
                visited[v] = 1;
                level[v] = level[u] + 1;
                ways[v] = ways[u];
                saturated[v] = saturated[u];
                parent[v] = u;
                queue.push_back(v);
            } else if (level[v] == level[u] + 1) {
                bool overflow = false;
                ways[v] = saturatingAdd(ways[v], ways[u], overflow);
                saturated[v] = (saturated[v] || saturated[u] || overflow) ? 1 : 0;
            }
        }
    }

    if (!visited[t]) return;  // non dovrebbe accadere: il cammino minimax esiste

    result.minLengthComputed = true;
    result.minLength = level[t] + 1;  // nodi = archi + 1
    result.minLengthCount = ways[t];
    result.minLengthCountSaturated = saturated[t] != 0;

    std::vector<NodeId> chain;
    for (NodeId v = t; v != s; v = parent[v]) chain.push_back(v);
    chain.push_back(s);
    std::reverse(chain.begin(), chain.end());
    result.minLengthPath.reserve(chain.size());
    for (NodeId id : chain) result.minLengthPath.push_back(graph_.asnOf(id));
}