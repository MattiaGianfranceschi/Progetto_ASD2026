#ifndef SOLVER_H
#define SOLVER_H

#include "ASGraph.h"  // per ASGraph, ASN e Weight

#include <vector>
#include <cstddef>
#include <cstdint>

enum class SolveStatus {
    Ok,            // cammino trovato
    NoPath,        // nodi validi ma in componenti connesse separate
    InvalidASN,    // almeno uno dei due ASN e' 0
    EmptyGraph,    // il grafo non contiene nodi
    NodeNotFound   // almeno uno dei due ASN non e' presente nel grafo
};

enum class CountVersion {
    Classic,    // versione 1: conteggio classico (limite inferiore)
    MinLength,  // versione 2: cammini minimax con il minor numero di nodi (esatto)
    Both        // entrambe le versioni
};

// Risultato di una ricerca minimax tra due AS.
struct MinimaxResult {
    SolveStatus status = SolveStatus::NoPath;

    ASN source = 0;
    ASN target = 0;

    // Peso del cammino minimax: il minimo, tra tutti i cammini source->target,
    // del massimo peso degli archi attraversati. Valido solo se status == Ok.
    Weight weight = 0;

    // Sequenza degli ASN di un cammino minimax, da source a target, estremi
    // inclusi. Vuota se status != Ok.
    std::vector<ASN> path;

    bool classicComputed = false;
    std::uint64_t classicCount = 0;
    bool classicCountSaturated = false;

    bool minLengthComputed = false;
    std::size_t minLength = 0;
    std::uint64_t minLengthCount = 0;
    bool minLengthCountSaturated = false;
    std::vector<ASN> minLengthPath;

    std::size_t nodesSettled = 0;
    std::size_t edgesExamined = 0;
    std::size_t bfsNodesVisited = 0;    // versione 2: nodi estratti dalla BFS
    std::size_t bfsEdgesExamined = 0;   // versione 2: archi scorsi dalla BFS

    bool ok() const noexcept { return status == SolveStatus::Ok; }
};

// Cammino minimax tra due AS con Dijkstra modificato.
//
// Il Solver mantiene un riferimento al grafo, che deve restare in vita (e non
// venire modificato) mentre lo si usa.
class Solver {
public:
    explicit Solver(const ASGraph& graph) : graph_(graph) {}

    // Calcola il peso minimax tra due AS e un cammino che lo realizza.
    MinimaxResult solve(ASN source, ASN target, CountVersion version = CountVersion::Both) const;

private:

    void countMinLength(NodeId source, NodeId target, Weight limit, MinimaxResult& result) const;

    const ASGraph& graph_;

};

#endif  // SOLVER_H