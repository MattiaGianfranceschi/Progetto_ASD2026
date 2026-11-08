#ifndef DATALOADER_H
#define DATALOADER_H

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

    bool nextPath(ASPath& path);

    std::size_t pathsRead() const noexcept { return pathsRead_; }

    std::size_t linesSkipped() const noexcept { return linesSkipped_; }

private:
    std::string filename_;
    std::size_t pathBlock_;
    char asSeparator_;

    std::size_t pathsRead_ = 0;
    std::size_t linesSkipped_ = 0;
};

#endif