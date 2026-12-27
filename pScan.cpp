#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#else
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define closesocket close
#endif

#include <atomic>
#include <chrono>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
HANDLE hConsole;
#endif
std::mutex printMutex;
std::atomic<int> scannedCount(0);
std::atomic<int> openCount(0);

void setColor(int color) {
#ifdef _WIN32
    SetConsoleTextAttribute(hConsole, color);
#else
    static const char* codes[] = { "12;12;12", "0;55;218", "19;161;14", "58;150;221",
                                   "197;15;31", "136;23;152", "193;156;0", "204;204;204",
                                   "118;118;118", "59;120;255", "22;198;12", "97;214;214",
                                   "231;72;86", "180;0;158", "249;241;165", "242;242;242" };
    std::cout << "\033[38;2;" << codes[color & 15] << "m";
#endif
}

void clearLine() {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    GetConsoleScreenBufferInfo(hConsole, &csbi);
    COORD pos = {0, csbi.dwCursorPosition.Y};
    DWORD written;
    FillConsoleOutputCharacterA(hConsole, ' ', csbi.dwSize.X, pos, &written);
    FillConsoleOutputAttribute(hConsole, 7, csbi.dwSize.X, pos, &written);
    SetConsoleCursorPosition(hConsole, pos);
#else
    std::cout << "\033[2K\r";
#endif
}

static void setTitle(const std::string& title) {
#ifdef _WIN32
    SetConsoleTitleA(title.c_str());
#else
    std::cout << "\033]0;" << title << "\007" << std::flush;
#endif
}

static void pauseEnd() {
#ifdef _WIN32
    system("pause");
#else
    if (isatty(STDIN_FILENO)) {
        std::cout << "Press enter to continue . . . " << std::flush;
        std::string line;
        if (std::cin.peek() == '\n') std::cin.get();
        std::getline(std::cin, line);
    }
#endif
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
#ifdef _WIN32
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
#endif
    setTitle("pScan Developed by: @rhino241");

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
        pauseEnd();
        return 1;
    }
    setColor(7);
    std::cout << "Enter the start of the port range: ";
    setColor(6);
    if (!(std::cin >> startPort)) {
        setColor(4);
        std::cout << "Invalid start port." << std::endl;
        pauseEnd();
        return 1;
    }
    setColor(7);
    std::cout << "Enter the end of the port range: ";
    setColor(6);
    if (!(std::cin >> endPort)) {
        setColor(4);
        std::cout << "Invalid end port." << std::endl;
        pauseEnd();
        return 1;
    }
    setColor(7);
    std::cout << "Enter scan interval in ms: ";
    setColor(6);
    if (!(std::cin >> interval) || interval < 0) {
        setColor(4);
        std::cout << "Invalid interval." << std::endl;
        pauseEnd();
        return 1;
    }

    if (startPort < 0 || endPort > 65535 || startPort > endPort) {
        setColor(4);
        std::cout << "Port range must be 0-65535 with start <= end." << std::endl;
        pauseEnd();
        return 1;
    }

#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* res = nullptr;
    if (getaddrinfo(target.c_str(), nullptr, &hints, &res) != 0 || !res) {
        setColor(4);
        std::cout << "Could not resolve " << target << std::endl;
        setColor(7);
        #ifdef _WIN32
        WSACleanup();
#endif
        pauseEnd();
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
        setTitle(title);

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

#ifdef _WIN32
            u_long nonBlocking = 1;
            ioctlsocket(sock, FIONBIO, &nonBlocking);
#else
            fcntl(sock, F_SETFL, fcntl(sock, F_GETFL, 0) | O_NONBLOCK);
#endif
            connect(sock, (sockaddr*)&addr, sizeof(addr));

            fd_set writeSet, errorSet;
            FD_ZERO(&writeSet);
            FD_ZERO(&errorSet);
            FD_SET(sock, &writeSet);
            FD_SET(sock, &errorSet);

            timeval timeout{};
            timeout.tv_sec = 0;
            timeout.tv_usec = 500000;

#ifdef _WIN32
            int result = select(0, NULL, &writeSet, &errorSet, &timeout);
#else
            int result = select(sock + 1, NULL, &writeSet, &errorSet, &timeout);
#endif
            if (result > 0 && FD_ISSET(sock, &writeSet) && !FD_ISSET(sock, &errorSet)) {
                int error = 0;
                socklen_t len = sizeof(error);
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

#ifdef _WIN32
        Sleep(interval < 15 ? 15 : interval);
#else
        usleep((interval < 15 ? 15 : interval) * 1000);
#endif
    }

    for (auto& w : workers) w.join();
    std::sort(openPorts.begin(), openPorts.end());

    auto end = std::chrono::steady_clock::now();
    long long elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::string title = "Target|" + ip + "|    Scanned|" + std::to_string(scannedCount.load()) +
                        "|    Open|" + std::to_string(openCount.load()) + "|";
    setTitle(title);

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

    #ifdef _WIN32
        WSACleanup();
#endif
    pauseEnd();
    return 0;
}
