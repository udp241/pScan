// pScan - multi-threaded port scanner
// build: g++ pScan.cpp -o pScan.exe -std=c++17 -static -lws2_32

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <atomic>
#include <chrono>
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

// clear the current line
void clearLine() {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    GetConsoleScreenBufferInfo(hConsole, &csbi);
    COORD pos = {0, csbi.dwCursorPosition.Y};
    DWORD written;
    FillConsoleOutputCharacterA(hConsole, ' ', csbi.dwSize.X, pos, &written);
    FillConsoleOutputAttribute(hConsole, 7, csbi.dwSize.X, pos, &written);
    SetConsoleCursorPosition(hConsole, pos);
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

    std::string ip;
    int startPort, endPort, interval;

    setColor(7);
    std::cout << "Enter the target IP address: ";
    setColor(6);
    std::cin >> ip;
    setColor(7);
    std::cout << "Enter the start of the port range: ";
    setColor(6);
    std::cin >> startPort;
    setColor(7);
    std::cout << "Enter the end of the port range: ";
    setColor(6);
    std::cin >> endPort;
    setColor(7);
    std::cout << "Enter scan interval in ms: ";
    setColor(6);
    std::cin >> interval;

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    std::vector<int> openPorts;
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

        std::thread([port, &ip, &openPorts]() {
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
        }).detach();

        Sleep(interval < 15 ? 15 : interval);
    }

    Sleep(2000);  // let the last ports finish

    auto end = std::chrono::steady_clock::now();
    long long elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::string title = "Target|" + ip + "|    Scanned|" + std::to_string(scannedCount.load()) +
                        "|    Open|" + std::to_string(openCount.load()) + "|";
    SetConsoleTitleA(title.c_str());

    setColor(4);
    std::cout << "\n\nScan Complete! Elapsed time: ";
    setColor(6);
    std::cout << elapsed << std::endl;
    setColor(7);

    WSACleanup();
    system("pause");
    return 0;
}
