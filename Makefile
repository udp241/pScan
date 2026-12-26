CXX = g++
CXXFLAGS ?= -O2 -Wall -std=c++17

ifeq ($(OS),Windows_NT)
all: pScan.exe

pScan.exe: pScan.cpp
	$(CXX) $(CXXFLAGS) -static pScan.cpp -o pScan.exe -lws2_32
else
all: pScan

pScan: pScan.cpp
	$(CXX) $(CXXFLAGS) pScan.cpp -o pScan -pthread
endif

clean:
	rm -f pScan pScan.exe
