#pragma once
#include <string>
#include <thread>
#include <functional>
#include <atomic>
#include <vector>
#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

class HttpServer {
public:
    using Handler = std::function<std::string(const std::string& path)>;

    HttpServer(int port, Handler handler)
        : port_(port), handler_(std::move(handler)), running_(false) {}

    ~HttpServer() { stop(); }

    bool start() {
#ifdef _WIN32
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            return false;
        }
#endif
        server_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
        if (server_fd_ < 0) return false;

        int opt = 1;
#ifdef _WIN32
        setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
        setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(static_cast<uint16_t>(port_));

        if (bind(server_fd_, (sockaddr*)&addr, sizeof(addr)) < 0) {
            close_socket(server_fd_);
            server_fd_ = -1;
            return false;
        }
        if (listen(server_fd_, 16) < 0) {
            close_socket(server_fd_);
            server_fd_ = -1;
            return false;
        }
        running_ = true;
        thread_ = std::thread([this] { loop(); });
        return true;
    }

    void stop() {
        if (!running_) return;
        running_ = false;
        poke();
        if (thread_.joinable()) thread_.join();
        if (server_fd_ >= 0) {
            close_socket(server_fd_);
            server_fd_ = -1;
        }
#ifdef _WIN32
        WSACleanup();
#endif
    }

private:
    void loop() {
        while (running_) {
            sockaddr_in cli{};
#ifdef _WIN32
            int len = sizeof(cli);
#else
            socklen_t len = sizeof(cli);
#endif
            int cfd = ::accept(server_fd_, (sockaddr*)&cli, &len);
            if (cfd < 0) {
                if (!running_) break;
                continue;
            }
            char buf[2048];
#ifdef _WIN32
            int n = recv(cfd, buf, sizeof(buf) - 1, 0);
#else
            ssize_t n = recv(cfd, buf, sizeof(buf) - 1, 0);
#endif
            if (n > 0) {
                buf[n] = '\0';
                std::string s(buf);
                auto sp = s.find(' ');
                auto sp2 = s.find(' ', sp + 1);
                std::string path = "/";
                if (sp != std::string::npos && sp2 != std::string::npos) {
                    path = s.substr(sp + 1, sp2 - sp - 1);
                }
                std::string body = handler_(path);
                std::string content_type = "text/plain";
                if (path == "/") content_type = "text/plain";
                std::string resp = "HTTP/1.1 200 OK\r\nContent-Type: " + content_type +
                                   "\r\nContent-Length: " + std::to_string(body.size()) +
                                   "\r\nConnection: close\r\n\r\n" + body;
#ifdef _WIN32
                send(cfd, resp.c_str(), (int)resp.size(), 0);
                closesocket(cfd);
#else
                send(cfd, resp.c_str(), resp.size(), 0);
                close(cfd);
#endif
            } else {
#ifdef _WIN32
                closesocket(cfd);
#else
                close(cfd);
#endif
            }
        }
    }

    void poke() {
#ifdef _WIN32
        SOCKET s = ::socket(AF_INET, SOCK_STREAM, 0);
#else
        int s = ::socket(AF_INET, SOCK_STREAM, 0);
#endif
        if (s < 0) return;
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons((uint16_t)port_);
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
#ifdef _WIN32
        ::connect(s, (sockaddr*)&addr, sizeof(addr));
        closesocket(s);
#else
        ::connect(s, (sockaddr*)&addr, sizeof(addr));
        close(s);
#endif
    }

    static void close_socket(int fd) {
#ifdef _WIN32
        closesocket(fd);
#else
        close(fd);
#endif
    }

private:
    int port_;
    Handler handler_;
#ifdef _WIN32
    SOCKET server_fd_{INVALID_SOCKET};
#else
    int server_fd_{-1};
#endif
    std::thread thread_;
    std::atomic<bool> running_;
};
