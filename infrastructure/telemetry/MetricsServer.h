#pragma once
#include <sstream>
#include "HttpServer.h"
#include "MetricsRegistry.h"
#include "../health/HealthChecker.h"

class MetricsServer {
public:
    MetricsServer(int metrics_port, int health_port, MetricsRegistry& reg, HealthChecker& hc)
        : reg_(reg), hc_(hc),
          metrics_server_(metrics_port, [this](const std::string& path) { return handle(path); }),
          health_server_(health_port, [this](const std::string& path) { return handle(path); }) {}

    bool start() {
        bool a = metrics_server_.start();
        bool b = health_server_.start();
        return a && b;
    }

    void stop() {
        metrics_server_.stop();
        health_server_.stop();
    }

private:
    std::string handle(const std::string& path) {
        if (path == "/metrics") {
            std::ostringstream os;
            os << "# HELP hatch_lines_generated_total Total number of hatch lines generated\n";
            os << "# TYPE hatch_lines_generated_total counter\n";
            os << "hatch_lines_generated_total " << reg_.lines_generated_total.load() << "\n\n";
            os << "# HELP hatch_generation_duration_seconds Time it took to generate last hatch (seconds)\n";
            os << "# TYPE hatch_generation_duration_seconds gauge\n";
            os << "hatch_generation_duration_seconds " << reg_.generation_duration_seconds.load() << "\n";
            return os.str();
        } else if (path == "/healthz") {
            return hc_.is_ready() ? "OK" : "STARTING";
        } else {
            return "OK";
        }
    }

    MetricsRegistry& reg_;
    HealthChecker& hc_;
    HttpServer metrics_server_;
    HttpServer health_server_;
};
