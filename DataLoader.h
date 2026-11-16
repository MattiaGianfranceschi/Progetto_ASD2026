#ifndef DATALOADER_H
#define DATALOADER_H

#include <bzlib.h>
#include <cstdio>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

using ASN = std::uint32_t;

using ASPath = std::vector<ASN>;

class DataLoaderError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class DataLoader {
public:

    explicit DataLoader(const std::string& filename,
                        std::size_t pathBlock = 1,
                        char asSeparator = '|');

    ~DataLoader();

    DataLoader(const DataLoader&) = delete;
    DataLoader& operator=(const DataLoader&) = delete;

    bool nextPath(ASPath& path);

    std::size_t pathsRead() const noexcept { return pathsRead_; }

    std::size_t linesSkipped() const noexcept { return linesSkipped_; }

private:

    bool fillBuffer();
    void closeBz() noexcept;
    bool readLine(std::string& line);
    bool parseLine(const std::string& line, ASPath& path) const;

    std::string filename_;
    std::size_t pathBlock_;
    char asSeparator_;

    std::FILE* file_ = nullptr;
    BZFILE* bz_ = nullptr;
    bool finished_ = false;

    std::vector<char> buffer_;
    std::size_t bufPos_ = 0;
    std::size_t bufLen_ = 0;
    std::string line_;

    std::size_t pathsRead_ = 0;
    std::size_t linesSkipped_ = 0;
};

#endif