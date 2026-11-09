#include "Solver.h"

MinimaxResult Solver::solve(ASN source, ASN target) const {
    static_cast<void>(graph_);  // il grafo verra' consultato dai commit successivi

    MinimaxResult result;
    result.source = source;
    result.target = target;
    return result;
}