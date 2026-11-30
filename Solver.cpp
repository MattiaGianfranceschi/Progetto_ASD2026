#include "Solver.h"

#include <algorithm>
#include <functional>
#include <queue>
#include <utility>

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
        return result;
    } // costo 0, un solo cammino (quello di un solo nodo)

    return result;


    const std::size_t n = graph_.numNodes();
    std::vector<Weight> dist(n, 0);
    std::vector<NodeId> parent(n, 0);
    std::vector<char> reached(n, 0);
    std::vector<char> settled(n, 0);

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
                queue.push(QueueItem(candidate, v));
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
    return result;

}