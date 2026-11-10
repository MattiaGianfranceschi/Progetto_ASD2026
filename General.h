#ifndef GENERAL_H
#define GENERAL_H

#include <iostream>
#include <string>

class General {
public:
    explicit General(std::istream& in = std::cin, std::ostream& out = std::cout);

    General(const General&) = delete;
    General& operator=(const General&) = delete;

    int run(const std::string& initialFile = ""); // Avvia l'interfaccia

private:
    std::istream& in_;
    std::ostream& out_;
};

#endif