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

MinimaxResult Solver::solve(ASN source, ASN target) const {
    MinimaxResult result;  // status predefinito: NoPath
    result.source = source;
    result.target = target;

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

    if (s == t) {
        result.status = SolveStatus::Ok;
        result.weight = 0;
        result.path.push_back(source);       
        result.classicComputed = true;
        result.classicCount = 1;
        return result;
    } // costo 0, un solo cammino (quello di un solo nodo)

    const std::size_t n = graph_.numNodes();
    std::vector<Weight> dist(n, 0);
    std::vector<NodeId> parent(n, 0);
    std::vector<char> reached(n, 0);
    std::vector<char> settled(n, 0);
    std::vector<std::uint64_t> count(n, 0);
    std::vector<char> saturated(n, 0);       // contatore andato in overflow

    using QueueItem = std::pair<Weight, NodeId>;
    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> queue;
    
    reached[s] = 1;
    dist[s] = 0;
    parent[s] = s;
    count[s] = 1;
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
                count[v] = count[u];
                saturated[v] = saturated[u];
                queue.push(QueueItem(candidate, v));
            } else if(candidate == dist[v]){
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
    result.classicComputed = true;
    result.classicCount = count[t];
    result.classicCountSaturated = saturated[t] != 0;
    return result;

}