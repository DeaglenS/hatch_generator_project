#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include <cstdlib>
#include <optional>
#include <sstream>
#include "../../domain/entities/Point2.h"
#include "../../domain/entities/Line2.h"
#include "../../domain/models/HatchConfig.h"
#include "../../application/services/HatchGeneratorService.h"
#include "../../infrastructure/telemetry/MetricsRegistry.h"
#include "../../infrastructure/health/HealthChecker.h"
#include "../../infrastructure/telemetry/MetricsServer.h"
#include "../../infrastructure/telemetry/OtlpTracer.h"
#include "../exporters/SvgExporter.h"

struct Args {
    double angle = 45.0;
    double step = 1.0;
    std::optional<std::string> svg;
    std::vector<Point2> rect = {{0, 0}, {10, 0}, {10, 10}, {0, 10}};
    int metrics_port = 8080;
    int health_port = 8081;
    std::string otel_endpoint = "";
    int serve_seconds = 0;
};

static std::vector<std::string> split(const std::string& s, char d) {
    std::vector<std::string> v;
    std::string cur;
    std::istringstream is(s);
    while (std::getline(is, cur, d)) v.push_back(cur);
    return v;
}

static std::optional<std::vector<Point2>> parse_rect(const std::string& s) {
    auto parts = split(s, ',');
    if (parts.size() != 4) return std::nullopt;
    try {
        double x0 = std::stod(parts[0]);
        double y0 = std::stod(parts[1]);
        double x1 = std::stod(parts[2]);
        double y1 = std::stod(parts[3]);
        std::vector<Point2> r = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
        return r;
    } catch (...) {
        return std::nullopt;
    }
}

static std::optional<std::vector<Point2>> parse_poly(const std::string& s) {
    std::vector<Point2> pts;
    auto pairs = split(s, ';');
    if (pairs.size() < 3) return std::nullopt;
    try {
        for (const auto& pr : pairs) {
            auto xy = split(pr, ',');
            if (xy.size() != 2) return std::nullopt;
            double x = std::stod(xy[0]);
            double y = std::stod(xy[1]);
            pts.push_back(Point2{x, y});
        }
        return pts;
    } catch (...) {
        return std::nullopt;
    }
}

static Args parse_args(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        auto next = [&](double& dst) {
            if (i + 1 < argc) {
                dst = std::stod(argv[++i]);
            }
        };
        auto nexts = [&](std::string& dst) {
            if (i + 1 < argc) {
                dst = argv[++i];
            }
        };
        if (arg == "--angle") {
            next(a.angle);
        } else if (arg == "--step") {
            next(a.step);
        } else if (arg == "--svg") {
            std::string p;
            nexts(p);
            a.svg = p;
        } else if (arg == "--rect") {
            std::string p;
            nexts(p);
            auto r = parse_rect(p);
            if (r) a.rect = *r;
        } else if (arg == "--poly") {
            std::string p;
            nexts(p);
            auto r = parse_poly(p);
            if (r) a.rect = *r;
        } else if (arg == "--metrics-port") {
            double v = 0;
            next(v);
            a.metrics_port = (int)v;
        } else if (arg == "--health-port") {
            double v = 0;
            next(v);
            a.health_port = (int)v;
        } else if (arg == "--otel-endpoint") {
            std::string p;
            nexts(p);
            a.otel_endpoint = p;
        } else if (arg == "--serve") {
            double v = 0;
            next(v);
            a.serve_seconds = (int)v;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: ./hatch_generator --angle <deg> --step <s> [--rect x0,y0,x1,y1 | --poly x1,y1;...;xn,yn] [--svg out.svg]\n"
                      << "       [--metrics-port 8080] [--health-port 8081] [--otel-endpoint http://localhost:4318/v1/traces]\n"
                      << "       [--serve 30]\n";
            std::exit(0);
        }
    }
    return a;
}

int main(int argc, char** argv) {
    auto args = parse_args(argc, argv);

    MetricsRegistry registry;
    HealthChecker health;
    MetricsServer servers(args.metrics_port, args.health_port, registry, health);
    servers.start();

    OtlpTracer tracer(args.otel_endpoint);

    HatchGeneratorService gen;
    HatchConfig cfg{args.angle, args.step};

    auto t0 = std::chrono::steady_clock::now();
    auto lines = tracer.with_span("generate_hatch", [&] {
        return gen.generate(args.rect, cfg);
    });
    auto t1 = std::chrono::steady_clock::now();

    double dt = std::chrono::duration<double>(t1 - t0).count();
    registry.add_lines((long long)lines.size());
    registry.set_duration(dt);
    health.mark_ready();

    int idx = 1;
    for (const auto& l : lines) {
        std::cout << "Line " << idx++ << ": (" << l.start.x << "," << l.start.y
                  << ") -> (" << l.end.x << "," << l.end.y << ")\n";
    }

    if (args.svg) {
        SvgExporter::write(*args.svg, args.rect, lines);
        std::cerr << "SVG written to: " << *args.svg << "\n";
    }

    if (args.serve_seconds > 0) {
        std::this_thread::sleep_for(std::chrono::seconds(args.serve_seconds));
    }

    servers.stop();
    return 0;
}
