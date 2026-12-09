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
#include <map>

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

struct BatchSummary {
    bool ok = false;
    std::string error;
    std::size_t requested = 0;
    std::size_t completed = 0;           // query eseguite
    std::size_t found = 0;               // query andate a buon fine (con un cammino)
    std::size_t classicSaturated = 0;    // conteggi della versione 1 andati in overflow
    std::size_t minLengthSaturated = 0;  // idem per la versione 2
    std::int64_t totalNanos = 0;
    std::int64_t minNanos = 0;
    std::int64_t maxNanos = 0;
    double avgNanos = 0;                 // tempo medio per query
    double avgWeight = 0;                // peso minimax medio (query con cammino)
    double avgMinLength = 0;             // lunghezza media dei cammini piu' corti (nodi)
    std::uint64_t seed = 0;              // seme del generatore casuale usato dal batch
    std::size_t componentSize = 0;       // nodi tra cui sono state estratte le coppie
};

struct ExportResult {
    bool ok = false;
    std::string error;
    std::vector<std::string> files;      // file scritti
};

struct NetworkStats {
    std::size_t numNodes = 0;
    std::size_t numEdges = 0;
    std::size_t largestComponentSize = 0;   // nodi della componente massimale
    std::size_t largestComponentEdges = 0;
    Weight largestComponentWeight = 0;      // somma delle frequenze dei suoi archi
    std::map<Weight, std::size_t> edgeWeightDistribution;  // frequenza -> numero di archi
};

class General {
public:

    // Limite al numero di query di un batch.
    static constexpr std::size_t kMaxBatchQueries = 1000000;

    explicit General(std::istream& in = std::cin, std::ostream& out = std::cout);

    General(const General&) = delete;
    General& operator=(const General&) = delete;

    int run(const std::string& initialFile = ""); // Avvia l'interfaccia

    LoadRecord loadDataset(const std::string& path);

    const NetworkStats& computeStats();
    bool statsValid() const noexcept { return statsValid_; }

    const QueryRecord& runQuery(ASN source, ASN target, QueryOrigin origin = QueryOrigin::Manual);

    // Estrae due AS distinti, uniformemente, tra i nodi della componente
    // connessa massimale (cosi' esiste sempre un cammino).
    bool randomPair(ASN& source, ASN& target, std::string& error);

    BatchSummary runRandomQueries(std::size_t n, bool showProgress = false);

    ExportResult exportStats(const std::string& name);
    
    // Seme del generatore casuale.
    void setSeed(std::uint64_t seed);
    std::uint64_t seed() const noexcept { return seed_; }

    const ASGraph& graph() const noexcept { return graph_; }
    bool hasGraph() const noexcept { return graph_.numNodes() > 0; }
    const std::vector<std::string>& datasetFiles() const noexcept { return datasetFiles_; }
    const std::vector<LoadRecord>& loads() const noexcept { return loads_; }
    const std::vector<QueryRecord>& queries() const noexcept { return queries_; }
    const std::vector<BatchSummary>& batches() const noexcept { return batches_; }
    const NetworkStats& stats() const noexcept { return stats_; }
    std::int64_t processNanos() const noexcept { return processNanos_; }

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
    bool promptCount(const std::string& prompt, std::size_t maxValue, std::size_t& value);
    bool requireGraph(const std::string& action);

    void printBanner();
    void printDatasetInfo(const LoadRecord& record);
    void printMenu();
    void mainMenu();
    void queryFlow();
    void batchFlow();
    void loadFlow();
    void exportFlow();
    void printQuery(const QueryRecord& record);
    void printBatch(const BatchSummary& summary);

    std::istream& in_;
    std::ostream& out_;
    bool eof_ = false;

    ASGraph graph_;
    std::vector<std::string> datasetFiles_;
    std::vector<LoadRecord> loads_;
    std::vector<QueryRecord> queries_;
    std::vector<BatchSummary> batches_;

    NetworkStats stats_;
    bool statsValid_ = false;

    std::int64_t processNanos_ = 0;

    std::mt19937_64 rng_;
    std::uint64_t seed_ = 0;
    
};

#endif