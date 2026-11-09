#include "ASGraph.h"

#include <stdexcept>

// Scheletro: il grafo e' sempre vuoto e ogni inserimento viene rifiutato.

bool ASGraph::addPath(const ASPath&) { return false; }

std::size_t ASGraph::numNodes() const noexcept { return 0; }
std::size_t ASGraph::numEdges() const noexcept { return 0; }
std::size_t ASGraph::pathsAdded() const noexcept { return 0; }
std::size_t ASGraph::pathsRejected() const noexcept { return 0; }

const Component& ASGraph::largestComponent() const { return largest_; }

bool ASGraph::inLargestComponent(NodeId) const { return false; }

bool ASGraph::findNode(ASN, NodeId&) const { return false; }

// Senza nodi, ogni indice e' inesistente.
ASN ASGraph::asnOf(NodeId) const { throw std::out_of_range("ASGraph: nodo inesistente"); }

const std::vector<Edge>& ASGraph::neighbors(NodeId) const {
    throw std::out_of_range("ASGraph: nodo inesistente");
}

bool ASGraph::edgeWeight(NodeId, NodeId, Weight&) const { return false; }