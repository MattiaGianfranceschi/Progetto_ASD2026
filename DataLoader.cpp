#include "DataLoader.h"

DataLoader::DataLoader(const std::string& filename, std::size_t pathBlock, char asSeparator)
    : filename_(filename), pathBlock_(pathBlock), asSeparator_(asSeparator) {}

bool DataLoader::nextPath(ASPath& path) {
    path.clear();
    return false; // Ritorna false a fine dile
}