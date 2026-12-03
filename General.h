#ifndef GENERAL_H
#define GENERAL_H

#include "ASGraph.h"
#include "DataLoader.h"

#include <iostream>
#include <string>
#include <cstddef>
#include <cstdint>
#include <vector>

struct LoadRecord {
    bool ok = false;
    std::string error;
    std::string file;

    std::size_t pathsRead = 0;      // cammini restituiti da DataLoader
    std::size_t pathsAdded = 0;     // cammini accettati da ASGraph
    std::size_t pathsRejected = 0;  // cammini rifiutati da ASGraph
    std::size_t linesSkipped = 0;   // righe scartate da DataLoader
    std::size_t nodesAfter = 0;     // dimensioni del grafo dopo il caricamento
    std::size_t edgesAfter = 0;

    std::int64_t loaderNanos = 0;   // tempo speso in DataLoader (lettura, bz2, parsing)
    std::int64_t graphNanos = 0;    // tempo speso in ASGraph (inserimenti + componente massimale)
    std::int64_t totalNanos = 0;    // tempo totale del caricamento
};

class General {
public:
    explicit General(std::istream& in = std::cin, std::ostream& out = std::cout);

    General(const General&) = delete;
    General& operator=(const General&) = delete;

    int run(const std::string& initialFile = ""); // Avvia l'interfaccia

    LoadRecord loadDataset(const std::string& path);

    const ASGraph& graph() const noexcept { return graph_; }
    bool hasGraph() const noexcept { return graph_.numNodes() > 0; }
    const std::vector<std::string>& datasetFiles() const noexcept { return datasetFiles_; }
    const std::vector<LoadRecord>& loads() const noexcept { return loads_; }

    static bool hasBz2Extension(const std::string& path);

private:

    void loadInto(ASGraph& target, LoadRecord& record);

    bool readLine(std::string& line);
    bool promptDatasetPath(const std::string& prompt, std::string& path);

    void printBanner();
    void printDatasetInfo(const LoadRecord& record);

    std::istream& in_;
    std::ostream& out_;
    bool eof_ = false;

    ASGraph graph_;
    std::vector<std::string> datasetFiles_;
    std::vector<LoadRecord> loads_;
    
};

#endif