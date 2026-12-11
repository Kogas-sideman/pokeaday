# The tests that run on a PC. From dsi-pokeaday:  make -C tests test
#   make -C tests data      makes a few Pokemon's card files in tests/data (needs Python)
#   make -C tests render    builds the program that draws both screens to PNG files

CXX      ?= g++
CXXFLAGS := -std=c++17 -O1 -g -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-result -Wno-format-truncation -I../source -I.
DATA_IDS := 1,25,37,81,128,132,150,172,793,984,1025

all: test

test: out/test_core
	./out/test_core

out/test_core: test_core.cpp host_hardware.cpp check.h $(wildcard ../source/*.h)
	mkdir -p out
	$(CXX) $(CXXFLAGS) -o $@ test_core.cpp host_hardware.cpp

render: out/render

out/render: render.cpp host_hardware.cpp $(wildcard ../source/*.h)
	mkdir -p out
	$(CXX) $(CXXFLAGS) -o $@ render.cpp host_hardware.cpp -lz

data:
	python3 ../build_dsi.py --text --ids $(DATA_IDS) --out data

.PHONY: all test render data
