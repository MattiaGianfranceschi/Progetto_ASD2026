#include "ASGraph.h"

#include <stdexcept>
#include <limits>
#include <algorithm>
#include <utility>

namespace {

constexpr Weight kMaxWeight = std::numeric_limits<Weight>::max();

// Chiave di un arco non orientato: (estremo minore, estremo maggiore). Impacchetta gli estremi in un unico intero a 64 bit.
std::uint64_t edgeKey(NodeId a, NodeId b) {
    if (a > b) std::swap(a, b);
    return (static_cast<std::uint64_t>(a) << 32) | b;
}

}

NodeId ASGraph::getOrCreateNode(ASN asn) {

    if (adj_.size() >= std::numeric_limits<NodeId>::max()) {
        throw std::length_error("ASGraph: troppi nodi");
    }
    const NodeId candidate = static_cast<NodeId>(adj_.size());

    const auto result = asnToId_.emplace(asn, candidate);
    if (!result.second) return result.first->second;

    idToAsn_.push_back(asn);
    adj_.emplace_back();
    return candidate;

}

void ASGraph::addEdgeOccurence(NodeId u, NodeId v){

    const NodeId lo = std::min(u, v);
    const NodeId hi = std::max(u, v);
    const std::uint64_t key = edgeKey(lo, hi);

    const auto it = edgeSlots_.find(key);
    if (it == edgeSlots_.end()) {
        EdgeSlots slots;
        slots.posInLow = static_cast<std::uint32_t>(adj_[lo].size());
        slots.posInHigh = static_cast<std::uint32_t>(adj_[hi].size());
        adj_[lo].push_back(Edge{hi, 1});
        adj_[hi].push_back(Edge{lo, 1});
        edgeSlots_.emplace(key, slots);
        ++numEdges_;
        return;
    }

    Weight& weightLow = adj_[lo][it->second.posInLow].weight;
    Weight& weightHigh = adj_[hi][it->second.posInHigh].weight;
    if (weightLow < kMaxWeight) {  // saturazione: i due contatori restano uguali
        ++weightLow;
        ++weightHigh;
    }

}

bool ASGraph::findNode(ASN asn, NodeId& id) const {
    const auto it = asnToId_.find(asn);
    if (it == asnToId_.end()) return false;
    id = it->second;
    return true;
}

ASN ASGraph::asnOf(NodeId id) const {
    if (id >= idToAsn_.size()) throw std::out_of_range("ASGraph: nodo inesistente");
    return idToAsn_[id];
}

const std::vector<Edge>& ASGraph::neighbors(NodeId id) const {
    if (id >= adj_.size()) throw std::out_of_range("ASGraph: nodo inesistente");
    return adj_[id];
}

bool ASGraph::addPath(const ASPath&) {

    bool valid = !path.empty();
    for (std::size_t i = 0; valid && i < path.size(); ++i) {
        if (path[i] == 0) valid = false;  // ASN 0 riservato (RFC 7607)
    }
    if (!valid) {
        ++pathsRejected_;
        return false;
    }

    NodeId previous = getOrCreateNode(path[0]);
    for (std::size_t i = 1; i < path.size(); ++i) {
        const NodeId current = getOrCreateNode(path[i]);
        if (current != previous) addEdgeOccurrence(previous, current);
        previous = current;
    }

    ++pathsAdded_;
    return true;

}

bool ASGraph::edgeWeight(NodeId u, NodeId v, Weight& weight) const {
    if (u == v || u >= adj_.size() || v >= adj_.size()) return false;

    const NodeId lo = std::min(u, v);
    const NodeId hi = std::max(u, v);
    const auto it = edgeSlots_.find(edgeKey(lo, hi));
    if (it == edgeSlots_.end()) return false;

    weight = adj_[lo][it->second.posInLow].weight;
    return true;
}

std::size_t ASGraph::numNodes() const noexcept { return 0; }
std::size_t ASGraph::numEdges() const noexcept { return 0; }
std::size_t ASGraph::pathsAdded() const noexcept { return 0; }
std::size_t ASGraph::pathsRejected() const noexcept { return 0; }

const Component& ASGraph::largestComponent() const { return largest_; }

bool ASGraph::inLargestComponent(NodeId) const { return false; }