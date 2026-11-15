#include "DataLoader.h"

namespace {

constexpr std::size_t kBufferSize = 1 << 16;

std::string bzMessage(int code) {
    switch (code) {
        case BZ_IO_ERROR:         return "errore di I/O";
        case BZ_UNEXPECTED_EOF:   return "file .bz2 troncato";
        case BZ_DATA_ERROR:       return "dati .bz2 corrotti";
        case BZ_DATA_ERROR_MAGIC: return "il file non e' in formato .bz2";
        case BZ_MEM_ERROR:        return "memoria insufficiente";
        default:                  return "errore libbz2 (codice " + std::to_string(code) + ")";
    }
}

}

DataLoader::DataLoader(const std::string& filename, std::size_t pathBlock, char asSeparator)
    : filename_(filename), pathBlock_(pathBlock), asSeparator_(asSeparator) {
        file_ = std::fopen(filename.c_str(), "rb");
    if (!file_) {
        throw DataLoaderError("impossibile aprire il file: " + filename);
    }

    int first = std::fgetc(file_);
    if (first == EOF) {
        const bool ioError = std::ferror(file_) != 0;
        std::fclose(file_);
        file_ = nullptr;
        throw DataLoaderError(ioError ? "errore di lettura del file: " + filename
                                      : "il file e' vuoto: " + filename);
    }

    std::ungetc(first, file_);

    int err = BZ_OK;
    bz_ = BZ2_bzReadOpen(&err, file_, 0, 0, nullptr, 0);
    if (!bz_) {
        std::fclose(file_);
        file_ = nullptr;
        throw DataLoaderError(filename + ": " + bzMessage(err));
    }

}

DataLoader::~DataLoader() {
    closeBz();
    if (file_) std::fclose(file_);
}

void DataLoader::closeBz() noexcept {
    if (bz_) {
        int err = BZ_OK;
        BZ2_bzReadClose(&err, bz_);
        bz_ = nullptr;
    }
}

// Decomprime il blocco successivo di dati in buffer_.
// Ritorna false solo quando non c'e' piu' nulla da leggere.
bool DataLoader::fillBuffer() {
    bufPos_ = bufLen_ = 0;
    while (!finished_) {
        int err = BZ_OK;
        const int n = BZ2_bzRead(&err, bz_, buffer_.data(), static_cast<int>(buffer_.size()));

        if (err == BZ_OK) {
            if (n > 0) {
                bufLen_ = static_cast<std::size_t>(n);
                return true;
            }
            continue;
        }

        if (err == BZ_STREAM_END) {

            finished_ = true;
            if (n > 0) {
                bufLen_ = static_cast<std::size_t>(n);
                return true;
            }
            continue;
        }

        throw DataLoaderError(filename_ + ": " + bzMessage(err));
    }
    return false;
}

bool DataLoader::nextPath(ASPath& path) {
    path.clear();
    return false; // Ritorna false a fine file
}