CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
LDLIBS    = -lbz2

LIB_SRC  = DataLoader.cpp ASGraph.cpp Solver.cpp General.cpp
HEADERS  = $(wildcard *.h)

all: ASGraph_Solver

ASGraph_Solver: $(LIB_SRC) main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $(LIB_SRC) main.cpp $(LDLIBS) -o $@

clean:
	rm -f ASGraph_Solver

.PHONY: all clean