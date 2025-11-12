#pragma once
#include <string>
#include <vector>
#include <chrono>
#include <sstream>
#include <thread>
#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#endif

class OtlpTracer {
public:
    explicit OtlpTracer(std::string endpoint) : endpoint_(std::move(endpoint)) {}

    template<typename F>
    auto with_span(const std::string& name, F&& f) -> decltype(f()) {
        auto t0 = std::chrono::steady_clock::now();
        try {
            auto res = f();
            auto t1 = std::chrono::steady_clock::now();
            send_span(name, t0, t1, true);
            return res;
        } catch (...) {
            auto t1 = std::chrono::steady_clock::now();
            send_span(name, t0, t1, false);
            throw;
        }
    }

private:
    void send_span(const std::string& name,
                   std::chrono::steady_clock::time_point t0,
                   std::chrono::steady_clock::time_point t1,
                   bool ok) {
        if (endpoint_.empty()) return;

        std::ostringstream body;
        body << R"({"resourceSpans":[{"resource":{"attributes":[{"key":"service.name","value":{"stringValue":"hatch-generator"}}]},"scopeSpans":[{"spans":[)"
             << R"({"name":")" << name << R"(","kind":1,"startTimeUnixNano":)"
             << (std::chrono::duration_cast<std::chrono::nanoseconds>(t0.time_since_epoch()).count())
             << R"(,"endTimeUnixNano":)"
             << (std::chrono::duration_cast<std::chrono::nanoseconds>(t1.time_since_epoch()).count())
             << R"(,"status":{"code":)" << (ok ? 1 : 2) << R"(}}])}]}]})";

        std::string host, path = "/v1/traces";
        int port = 80;
        if (endpoint_.rfind("http://", 0) == 0) {
            std::string rest = endpoint_.substr(7);
            auto slash = rest.find('/');
            std::string hostport = slash == std::string::npos ? rest : rest.substr(0, slash);
            path = slash == std::string::npos ? "/v1/traces" : rest.substr(slash);
            auto colon = hostport.find(':');
            if (colon == std::string::npos) {
                host = hostport;
            } else {
                host = hostport.substr(0, colon);
                port = std::stoi(hostport.substr(colon + 1));
            }
        } else {
            host = endpoint_;
        }

#ifdef _WIN32
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            return;
        }
#endif
        struct addrinfo hints {};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        struct addrinfo* res = nullptr;
        if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &res) != 0 || !res) {
#ifdef _WIN32
            WSACleanup();
#endif
            return;
        }
#ifdef _WIN32
        SOCKET s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (s == INVALID_SOCKET) {
            freeaddrinfo(res);
            WSACleanup();
            return;
        }
        if (connect(s, res->ai_addr, (int)res->ai_addrlen) != 0) {
            closesocket(s);
            WSACleanup();
            freeaddrinfo(res);
            return;
        }
#else
        int s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (s < 0) {
            freeaddrinfo(res);
            return;
        }
        if (connect(s, res->ai_addr, res->ai_addrlen) != 0) {
            close(s);
            freeaddrinfo(res);
            return;
        }
#endif
        freeaddrinfo(res);

        std::string payload = body.str();
        std::ostringstream req;
        req << "POST " << path << " HTTP/1.1\r\n"
            << "Host: " << host << "\r\n"
            << "Content-Type: application/json\r\n"
            << "Content-Length: " << payload.size() << "\r\n"
            << "Connection: close\r\n\r\n"
            << payload;

        auto reqs = req.str();
#ifdef _WIN32
        send(s, reqs.c_str(), (int)reqs.size(), 0);
        closesocket(s);
        WSACleanup();
#else
        send(s, reqs.c_str(), reqs.size(), 0);
        close(s);
#endif
    }

    std::string endpoint_;
};
