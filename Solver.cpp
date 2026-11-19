#include "Solver.h"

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
}