# pScan
Multi-threaded port scanner written in C++

## Build
```
g++ pScan.cpp -o pScan.exe -std=c++17 -static -lws2_32
```

Or just grab `pScan.exe` from the [Releases](https://github.com/udp241/pScan/releases) page.

## Usage
Run `pScan.exe`, enter the target, then the start and end of the port range and the scan interval in ms.
