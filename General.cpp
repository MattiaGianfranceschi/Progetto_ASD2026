#include "General.h"

General::General(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

// Scheletro: per ora non fa nulla.
int General::run(const std::string&) {
    static_cast<void>(in_);
    static_cast<void>(out_);
    return 0;
}