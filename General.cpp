#include "General.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <iomanip>
#include <memory>
#include <sstream>
#include <utility>

namespace {

using Clock = std::chrono::steady_clock;

std::int64_t nanosBetween(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(b - a).count();
}

// 1234 -> "1.23 us", 5000000 -> "5.00 ms" (ASCII, valido su ogni terminale).
std::string formatNanos(std::int64_t ns) {
    if (ns < 0) return "n/d";
    std::ostringstream o;
    o << std::fixed << std::setprecision(2);
    if (ns < 1000) {
        o << ns << " ns";
    } else if (ns < 1000000) {
        o << ns / 1e3 << " us";
    } else if (ns < 1000000000LL) {
        o << ns / 1e6 << " ms";
    } else {
        o << ns / 1e9 << " s";
    }
    return o.str();
}

std::string trim(const std::string& s) {
    const std::size_t begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) return "";
    const std::size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(begin, end - begin + 1);
}

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Toglie spazi e virgolette/apici attorno a un percorso.
std::string cleanPath(const std::string& raw) {
    std::string p = trim(raw);
    if (p.size() >= 2 && ((p.front() == '"' && p.back() == '"') ||
                          (p.front() == '\'' && p.back() == '\''))) {
        p = trim(p.substr(1, p.size() - 2));
    }
    return p;
}

}  // namespace

General::General(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

bool General::hasBz2Extension(const std::string& path) {
    static const std::string ext = ".bz2";
    if (path.size() <= ext.size()) return false;
    return toLower(path.substr(path.size() - ext.size())) == ext;
}

// ======================================================================
// Caricamento del dataset
// ======================================================================

// Legge il file con DataLoader e passa ogni cammino a ASGraph, misurando
// separatamente il tempo speso nei due moduli.
void General::loadInto(ASGraph& target, LoadRecord& record) {
    std::unique_ptr<DataLoader> loader;
    std::int64_t loaderNanos = 0;
    std::int64_t graphNanos = 0;

    try {
        loader.reset(new DataLoader(record.file));
        ASPath path;
        Clock::time_point last = Clock::now();
        while (true) {
            const bool more = loader->nextPath(path);
            const Clock::time_point afterLoad = Clock::now();
            loaderNanos += nanosBetween(last, afterLoad);
            if (!more) break;

            if (target.addPath(path)) {
                ++record.pathsAdded;
            } else {
                ++record.pathsRejected;
            }
            last = Clock::now();
            graphNanos += nanosBetween(afterLoad, last);
        }
        record.ok = true;
    } catch (const DataLoaderError& e) {
        record.error = e.what();
    } catch (const std::exception& e) {
        record.error = std::string("errore inatteso: ") + e.what();
    }

    if (loader) {
        record.pathsRead = loader->pathsRead();
        record.linesSkipped = loader->linesSkipped();
    }
    record.loaderNanos = loaderNanos;
    record.graphNanos = graphNanos;
}

LoadRecord General::loadDataset(const std::string& rawPath) {
    const Clock::time_point start = Clock::now();
    LoadRecord rec;
    rec.file = cleanPath(rawPath);

    if (rec.file.empty()) {
        rec.error = "percorso del file vuoto";
        return rec;
    }
    if (!hasBz2Extension(rec.file)) {
        rec.error = "il file deve avere estensione .bz2: " + rec.file;
        return rec;
    }

    // Si lavora su una copia: il grafo attuale cambia solo se il caricamento riesce.
    ASGraph candidate = graph_;
    loadInto(candidate, rec);
    if (!rec.ok) return rec;
    graph_ = std::move(candidate);

    // La componente connessa massimale (BFS) serve alle fasi successive: si
    // calcola subito e il tempo conta come tempo di ASGraph.
    const Clock::time_point t0 = Clock::now();
    graph_.largestComponent();
    rec.graphNanos += nanosBetween(t0, Clock::now());

    rec.nodesAfter = graph_.numNodes();
    rec.edgesAfter = graph_.numEdges();
    rec.totalNanos = nanosBetween(start, Clock::now());

    datasetFiles_.push_back(rec.file);
    loads_.push_back(rec);
    return rec;
}

// ======================================================================
// Input da tastiera
// ======================================================================

// Legge una riga intera: l'input sbagliato non lascia mai residui nel buffer e
// la fine dell'input (EOF) viene segnalata, evitando cicli infiniti.
bool General::readLine(std::string& line) {
    if (eof_) return false;
    if (!std::getline(in_, line)) {
        eof_ = true;
        return false;
    }
    return true;
}

// Ritorna false se l'utente annulla (invio vuoto) o l'input termina.
bool General::promptDatasetPath(const std::string& prompt, std::string& path) {
    std::string currentPrompt = prompt;
    while (true) {
        out_ << currentPrompt;
        out_.flush();
        std::string line;
        if (!readLine(line)) return false;
        const std::string p = cleanPath(line);
        if (p.empty()) return false;
        if (hasBz2Extension(p)) {
            path = p;
            return true;
        }
        out_ << "Il file deve avere estensione .bz2.\n";
        currentPrompt = "Inserisci il percorso del file .bz2 (invio vuoto per annullare): ";
    }
}

// ======================================================================
// Interfaccia
// ======================================================================

void General::printBanner() {
    out_ << "- ASGraph Solver - analisi sperimentale sulla topologia delle reti di Autonomous Systems\n\n";
}

void General::printDatasetInfo(const LoadRecord& rec) {
    out_ << "Dataset indicato: " << rec.file << "\n";
    if (!rec.ok) {
        out_ << "ERRORE nel caricamento: " << rec.error << "\n";
        return;
    }
    out_ << "Caricamento completato: " << rec.file << "\n"
         << "Cammini letti: " << rec.pathsRead << " (righe scartate: " << rec.linesSkipped << ")\n\n"
         << "- Analisi Strutturale del grafo -\n\n"
         << "Numero nodi: " << rec.nodesAfter << "\n"
         << "Numero archi: " << rec.edgesAfter << "\n"
         << "Tempi: DataLoader: " << formatNanos(rec.loaderNanos) << ", ASGraph: " << formatNanos(rec.graphNanos)
         << ", totale " << formatNanos(rec.totalNanos) << "\n";
}

int General::run(const std::string& initialFile) {
    printBanner();

    std::string path = cleanPath(initialFile);
    if (path.empty()) {
        if (!promptDatasetPath("Nessun dataset rilevato. Inserisci il percorso del file .bz2: ", path)) {
            if (!eof_) out_ << "Nessun dataset caricato.\n";
            return 0;
        }
    }
    printDatasetInfo(loadDataset(path));
    return 0;
}