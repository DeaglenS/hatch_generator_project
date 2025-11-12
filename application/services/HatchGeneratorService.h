#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <optional>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include "../../domain/interfaces/IHatchGenerator.h"

class HatchGeneratorService final : public IHatchGenerator {
public:
    std::vector<Line2> generate(const std::vector<Point2>& contour, const HatchConfig& cfg) override {
        if (contour.size() < 3) return {};
        
        double xmin = contour[0].x, xmax = contour[0].x;
        double ymin = contour[0].y, ymax = contour[0].y;
        for (const auto& p : contour) {
            xmin = std::min(xmin, p.x);
            xmax = std::max(xmax, p.x);
            ymin = std::min(ymin, p.y);
            ymax = std::max(ymax, p.y);
        }

        const double theta = cfg.angle_degrees * M_PI / 180.0;
        const double cs = std::cos(theta);
        const double sn = std::sin(theta);

        const double nx = -sn;
        const double ny = cs;
        const double dx = cs;
        const double dy = sn;

        auto dot = [](double ax, double ay, double bx, double by) {
            return ax * bx + ay * by;
        };
        
        Point2 corners[4] = {{xmin, ymin}, {xmax, ymin}, {xmax, ymax}, {xmin, ymax}};
        double minProj = dot(corners[0].x, corners[0].y, nx, ny);
        double maxProj = minProj;
        for (int i = 1; i < 4; ++i) {
            double d = dot(corners[i].x, corners[i].y, nx, ny);
            minProj = std::min(minProj, d);
            maxProj = std::max(maxProj, d);
        }

        const double step = std::max(1e-9, cfg.step);
        double start = std::floor(minProj / step) * step;
        std::vector<Line2> lines;
        lines.reserve(static_cast<size_t>((maxProj - minProj) / step + 4));

        auto intersectLineWithSegment = [&](double nx, double ny, double c, const Point2& a, const Point2& b) -> std::optional<Point2> {
            double dx = b.x - a.x;
            double dy = b.y - a.y;
            double denom = nx * dx + ny * dy;
            if (std::abs(denom) < 1e-12) return std::nullopt;
            double t = (c - (nx * a.x + ny * a.y)) / denom;
            if (t < -1e-12 || t > 1.0 + 1e-12) return std::nullopt;
            t = std::clamp(t, 0.0, 1.0);
            return Point2{a.x + t * dx, a.y + t * dy};
        };

        for (double c = start; c <= maxProj + 1e-9; c += step) {
            std::vector<Point2> intersections;
            intersections.reserve(contour.size());
            for (size_t i = 0; i < contour.size(); ++i) {
                const Point2& a = contour[i];
                const Point2& b = contour[(i + 1) % contour.size()];
                auto ip = intersectLineWithSegment(nx, ny, c, a, b);
                if (ip) intersections.push_back(*ip);
            }
            if (intersections.size() < 2) continue;

            std::vector<size_t> order(intersections.size());
            for (size_t i = 0; i < order.size(); ++i) order[i] = i;
            auto projAlongDir = [&](const Point2& p) {
                return p.x * dx + p.y * dy;
            };
            std::sort(order.begin(), order.end(), [&](size_t i, size_t j) {
                return projAlongDir(intersections[i]) < projAlongDir(intersections[j]);
            });

            for (size_t k = 0; k + 1 < order.size(); k += 2) {
                const Point2& p0 = intersections[order[k]];
                const Point2& p1 = intersections[order[k + 1]];
                if (std::abs(p0.x - p1.x) + std::abs(p0.y - p1.y) < 1e-12) continue;
                lines.push_back(Line2{p0, p1});
            }
        }
        return lines;
    }
};
