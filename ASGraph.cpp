#include "ASGraph.h"

#include <stdexcept>
#include <limits>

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

bool ASGraph::addPath(const ASPath&) { return false; }

std::size_t ASGraph::numNodes() const noexcept { return 0; }
std::size_t ASGraph::numEdges() const noexcept { return 0; }
std::size_t ASGraph::pathsAdded() const noexcept { return 0; }
std::size_t ASGraph::pathsRejected() const noexcept { return 0; }

const Component& ASGraph::largestComponent() const { return largest_; }

bool ASGraph::inLargestComponent(NodeId) const { return false; }

bool ASGraph::edgeWeight(NodeId, NodeId, Weight&) const { return false; }