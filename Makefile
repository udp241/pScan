CXX = g++
CXXFLAGS ?= -O2 -Wall -std=c++17

ifneq ($(OS),Windows_NT)
ifneq ($(findstring mingw,$(CXX)),)
OS = Windows_NT
endif
endif

ifeq ($(OS),Windows_NT)
WINDRES = $(if $(findstring mingw,$(CXX)),$(subst g++,windres,$(CXX)),windres)
all: pScan.exe

pScan.exe: pScan.cpp pscan.rc res/pscan.ico
	$(WINDRES) pscan.rc -O coff -o pscan.res
	$(CXX) $(CXXFLAGS) -static pScan.cpp pscan.res -o pScan.exe -lws2_32
else
all: pScan

pScan: pScan.cpp
	$(CXX) $(CXXFLAGS) pScan.cpp -o pScan -pthread
endif

clean:
	rm -f pScan pScan.exe pscan.res
