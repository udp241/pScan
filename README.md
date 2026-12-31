# pScan
Multi-threaded port scanner written in C++ for Windows and Linux

## Build
```
g++ pScan.cpp -o pScan.exe -std=c++17 -static -lws2_32
```

Linux:
```
make
```

or

```
g++ pScan.cpp -o pScan -std=c++17 -pthread
```

Or just grab `pScan.exe` from the [Releases](https://github.com/udp241/pScan/releases) page.

## Usage
Run `pScan.exe` (or `./pScan` on linux), enter the target, then the start and end of the port range and the scan interval in ms.
