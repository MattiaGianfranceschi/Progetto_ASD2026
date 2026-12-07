#ifndef ASGRAPH_H
#define ASGRAPH_H

#include "DataLoader.h"  // per i tipi ASN e ASPath

#include <unordered_map>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <map>

using NodeId = std::uint32_t; // Indice interno di un nodo. Gli ASN vengono rimappati in interi consecutivi da 0 a n-1, dove n è il numero di ASN

using Weight = std::uint64_t; // Peso degli archi

struct Edge { // Elemento della lista di adiacenza
    NodeId to;
    Weight weight;
};

struct Component { // Componente connessa
    std::vector<NodeId> nodes;
    std::size_t edgeCount = 0;
    Weight totalWeight = 0;
    ASN minAsn = 0;
};

class ASGraph {
public:
    ASGraph() = default;

    bool addPath(const ASPath& path); // Inserisce un cammino nel grafo

    std::size_t numNodes() const noexcept { return adj_.size(); };
    std::size_t numEdges() const noexcept { return numEdges_; };
    std::size_t pathsAdded() const noexcept { return pathsAdded_; };
    std::size_t pathsRejected() const noexcept { return pathsRejected_; };

    const Component& largestComponent() const; // Componente connessa massimale
    std::size_t largestComponentSize() const { return largestComponent().nodes.size(); }

    bool inLargestComponent(NodeId id) const; // true se il nodo appartiene alla componente connessa massimale. Lancia std::out_of_range se il nodo non esiste.

    std::map<Weight, std::size_t> edgeWeightDistribution() const;

    bool findNode(ASN asn, NodeId& id) const;

    ASN asnOf(NodeId id) const; // Indice interno --> ASN

    const std::vector<Edge>& neighbors(NodeId id) const; // Vicini di id

    std::size_t degree(NodeId id) const { return neighbors(id).size(); } // Num di archi su un nodo

    bool edgeWeight(NodeId u, NodeId v, Weight& weight) const;

private:

    struct EdgeSlots {
        std::uint32_t posInLow;
        std::uint32_t posInHigh;
    };

    NodeId getOrCreateNode(ASN asn);
    void addEdgeOccurrence(NodeId u, NodeId v);
    void computeLargestComponent() const;

    std::unordered_map<ASN, NodeId> asnToId_;
    std::vector<ASN> idToAsn_;  
    std::vector<std::vector<Edge>> adj_;
    std::unordered_map<std::uint64_t, EdgeSlots> edgeSlots_;
    std::unordered_map<Weight, std::size_t> weightCounts_;  // frequenza -> numero di archi

    std::size_t numEdges_ = 0;
    std::size_t pathsAdded_ = 0;
    std::size_t pathsRejected_ = 0;

    // Cache della componente massimale, invalidata da ogni inserimento.
    mutable bool cacheValid_ = false;
    mutable Component largest_;
    mutable std::vector<char> inLargest_;
};

#endif