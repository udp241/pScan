#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <atomic>
#include <chrono>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

HANDLE hConsole;
std::mutex printMutex;
std::atomic<int> scannedCount(0);
std::atomic<int> openCount(0);

void setColor(int color) {
    SetConsoleTextAttribute(hConsole, color);
}

void clearLine() {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    GetConsoleScreenBufferInfo(hConsole, &csbi);
    COORD pos = {0, csbi.dwCursorPosition.Y};
    DWORD written;
    FillConsoleOutputCharacterA(hConsole, ' ', csbi.dwSize.X, pos, &written);
    FillConsoleOutputAttribute(hConsole, 7, csbi.dwSize.X, pos, &written);
    SetConsoleCursorPosition(hConsole, pos);
}


static std::string normalizeTarget(std::string t) {
    size_t a = t.find_first_not_of(" \t");
    if (a == std::string::npos) return "";
    t = t.substr(a);
    size_t scheme = t.find("://");
    if (scheme != std::string::npos) t = t.substr(scheme + 3);
    if (!t.empty() && t[0] == '[') {
        size_t close = t.find(']');
        return close == std::string::npos ? t.substr(1) : t.substr(1, close - 1);
    }
    t = t.substr(0, t.find_first_of("/?#"));
    size_t at = t.rfind('@');
    if (at != std::string::npos) t = t.substr(at + 1);
    size_t colon = t.find(':');
    if (colon != std::string::npos && t.find(':', colon + 1) == std::string::npos) t = t.substr(0, colon);
    while (t.size() > 1 && t.back() == '.') t.pop_back();
    return t;
}

int main() {
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTitleA("pScan Developed by: @rhino241");

    setColor(4);
    std::cout << "****************************************" << std::endl;
    setColor(4);
    std::cout << "*";
    setColor(4);
    std::cout << "            Welcome to ";
    setColor(10);
    std::cout << "pScan";
    setColor(4);
    std::cout << "          ";
    std::cout << "*" << std::endl;
    setColor(4);
    std::cout << "*                                      *" << std::endl;
    setColor(4);
    std::cout << "*";
    setColor(4);
    std::cout << "      Multi-Threaded Port Scanner     ";
    setColor(4);
    std::cout << "*" << std::endl;
    setColor(4);
    std::cout << "*                                      *" << std::endl;
    setColor(4);
    std::cout << "*      Developed By: ";
    setColor(10);
    std::cout << "@rhino241";
    setColor(4);
    std::cout << "         *" << std::endl;
    setColor(4);
    std::cout << "****************************************" << std::endl;

    std::string target, ip;
    int startPort, endPort, interval;

    setColor(7);
    std::cout << "Enter the target IP address or hostname: ";
    setColor(6);
    if (!(std::cin >> target)) return 1;
    target = normalizeTarget(target);
    if (target.empty()) {
        setColor(4);
        std::cout << "No host found in the target." << std::endl;
        system("pause");
        return 1;
    }
    setColor(7);
    std::cout << "Enter the start of the port range: ";
    setColor(6);
    if (!(std::cin >> startPort)) {
        setColor(4);
        std::cout << "Invalid start port." << std::endl;
        system("pause");
        return 1;
    }
    setColor(7);
    std::cout << "Enter the end of the port range: ";
    setColor(6);
    if (!(std::cin >> endPort)) {
        setColor(4);
        std::cout << "Invalid end port." << std::endl;
        system("pause");
        return 1;
    }
    setColor(7);
    std::cout << "Enter scan interval in ms: ";
    setColor(6);
    if (!(std::cin >> interval) || interval < 0) {
        setColor(4);
        std::cout << "Invalid interval." << std::endl;
        system("pause");
        return 1;
    }

    if (startPort < 1 || endPort > 65535 || startPort > endPort) {
        setColor(4);
        std::cout << "Port range must be 1-65535 with start <= end." << std::endl;
        system("pause");
        return 1;
    }

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* res = nullptr;
    if (getaddrinfo(target.c_str(), nullptr, &hints, &res) != 0 || !res) {
        setColor(4);
        std::cout << "Could not resolve " << target << std::endl;
        setColor(7);
        WSACleanup();
        system("pause");
        return 1;
    }
    char resolved[INET_ADDRSTRLEN] = {0};
    inet_ntop(AF_INET, &((sockaddr_in*)res->ai_addr)->sin_addr, resolved, sizeof(resolved));
    freeaddrinfo(res);
    ip = resolved;
    if (ip != target) {
        setColor(7);
        std::cout << "Resolved " << target << " to " << ip << std::endl;
    }

    std::vector<int> openPorts;
    std::vector<std::thread> workers;
    auto start = std::chrono::steady_clock::now();

    for (int port = startPort; port <= endPort; ++port) {
        std::string title = "Target|" + ip + "|    Scanned|" + std::to_string(scannedCount.load()) +
                            "|    Open|" + std::to_string(openCount.load()) + "|";
        SetConsoleTitleA(title.c_str());

        {
            std::lock_guard<std::mutex> lock(printMutex);
            clearLine();
            setColor(8);
            std::cout << "\t[Scan] -> Trying " << ip << " | " << port << std::flush;
        }

        workers.emplace_back([port, &ip, &openPorts]() {
            SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            if (sock == INVALID_SOCKET) {
                scannedCount++;
                return;
            }

            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_port = htons(port);
            inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

            u_long nonBlocking = 1;
            ioctlsocket(sock, FIONBIO, &nonBlocking);
            connect(sock, (sockaddr*)&addr, sizeof(addr));

            fd_set writeSet, errorSet;
            FD_ZERO(&writeSet);
            FD_ZERO(&errorSet);
            FD_SET(sock, &writeSet);
            FD_SET(sock, &errorSet);

            timeval timeout{};
            timeout.tv_sec = 0;
            timeout.tv_usec = 500000;

            int result = select(0, NULL, &writeSet, &errorSet, &timeout);
            if (result > 0 && FD_ISSET(sock, &writeSet) && !FD_ISSET(sock, &errorSet)) {
                int error = 0;
                int len = sizeof(error);
                getsockopt(sock, SOL_SOCKET, SO_ERROR, (char*)&error, &len);
                if (error == 0) {
                    openCount++;
                    std::lock_guard<std::mutex> lock(printMutex);
                    clearLine();
                    setColor(8);
                    std::cout << "\t[Scan] -> ";
                    setColor(10);
                    std::cout << "Port open! -> " << ip << " | " << port << std::endl;
                    openPorts.push_back(port);
                }
            }

            closesocket(sock);
            scannedCount++;
        });

        Sleep(interval < 15 ? 15 : interval);
    }

    for (auto& w : workers) w.join();
    std::sort(openPorts.begin(), openPorts.end());

    auto end = std::chrono::steady_clock::now();
    long long elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::string title = "Target|" + ip + "|    Scanned|" + std::to_string(scannedCount.load()) +
                        "|    Open|" + std::to_string(openCount.load()) + "|";
    SetConsoleTitleA(title.c_str());

    setColor(4);
    std::cout << "\n\nScan Complete! Elapsed time: ";
    setColor(6);
    std::cout << elapsed << " ms" << std::endl;

    setColor(7);
    std::cout << "Open ports: ";
    if (openPorts.empty()) {
        std::cout << "none";
    } else {
        for (size_t i = 0; i < openPorts.size(); ++i) {
            if (i) std::cout << ", ";
            std::cout << openPorts[i];
        }
    }
    std::cout << std::endl;

    WSACleanup();
    system("pause");
    return 0;
}
