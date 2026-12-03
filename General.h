#ifndef GENERAL_H
#define GENERAL_H

#include "ASGraph.h"
#include "DataLoader.h"
#include "Solver.h"

#include <iostream>
#include <string>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <random>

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

enum class QueryOrigin { Manual, Random };

struct QueryRecord {
    QueryOrigin origin = QueryOrigin::Manual;
    MinimaxResult result;
    std::int64_t solveNanos = 0;     // tempo di Solver::solve (entrambe le versioni)
};

class General {
public:
    explicit General(std::istream& in = std::cin, std::ostream& out = std::cout);

    General(const General&) = delete;
    General& operator=(const General&) = delete;

    int run(const std::string& initialFile = ""); // Avvia l'interfaccia

    LoadRecord loadDataset(const std::string& path);

    const QueryRecord& runQuery(ASN source, ASN target, QueryOrigin origin = QueryOrigin::Manual);

    // Estrae due AS distinti, uniformemente, tra i nodi della componente
    // connessa massimale (cosi' esiste sempre un cammino).
    bool randomPair(ASN& source, ASN& target, std::string& error);

    // Seme del generatore casuale.
    void setSeed(std::uint64_t seed);
    std::uint64_t seed() const noexcept { return seed_; }

    const ASGraph& graph() const noexcept { return graph_; }
    bool hasGraph() const noexcept { return graph_.numNodes() > 0; }
    const std::vector<std::string>& datasetFiles() const noexcept { return datasetFiles_; }
    const std::vector<LoadRecord>& loads() const noexcept { return loads_; }
    const std::vector<QueryRecord>& queries() const noexcept { return queries_; }

    static bool hasBz2Extension(const std::string& path);
    
    // Interpreta "1239" o "AS1239". Rifiuta testo, 0 e valori oltre 32 bit.
    static bool parseASN(const std::string& text, ASN& out, std::string& error);
    // "AS1239 -> AS456 -> AS789"
    static std::string formatPath(const std::vector<ASN>& path);
    // Descrizione per l'utente di un esito del Solver.
    static std::string describeStatus(SolveStatus status, ASN source, ASN target);

private:

    void loadInto(ASGraph& target, LoadRecord& record);
    QueryRecord executeQuery(ASN source, ASN target, QueryOrigin origin);
    std::uint64_t freshSeed();

    bool readLine(std::string& line);
    bool promptChoice(const std::string& prompt, int lo, int hi, int& choice);
    bool promptDatasetPath(const std::string& prompt, std::string& path);
    bool promptASN(const std::string& label, ASN& value);
    bool requireGraph(const std::string& action);

    void printBanner();
    void printDatasetInfo(const LoadRecord& record);
    void printMenu();
    void mainMenu();
    void queryFlow();
    void printQuery(const QueryRecord& record);

    std::istream& in_;
    std::ostream& out_;
    bool eof_ = false;

    ASGraph graph_;
    std::vector<std::string> datasetFiles_;
    std::vector<LoadRecord> loads_;
    std::vector<QueryRecord> queries_;

    std::mt19937_64 rng_;
    std::uint64_t seed_ = 0;
    
};

#endif