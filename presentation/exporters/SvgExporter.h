#pragma once
#include <vector>
#include <fstream>
#include <limits>
#include <algorithm>
#include "../../domain/entities/Line2.h"
#include "../../domain/entities/Point2.h"

class SvgExporter {
public:
    static bool write(const std::string& filename,
                      const std::vector<Point2>& rect,
                      const std::vector<Line2>& lines) {
        if (rect.size() < 3) return false;
        
        double xmin = rect[0].x, xmax = rect[0].x;
        double ymin = rect[0].y, ymax = rect[0].y;
        for (auto& p : rect) {
            xmin = std::min(xmin, p.x);
            xmax = std::max(xmax, p.x);
            ymin = std::min(ymin, p.y);
            ymax = std::max(ymax, p.y);
        }
        double width = xmax - xmin, height = ymax - ymin;
        if (width <= 0 || height <= 0) return false;

        std::ofstream out(filename);
        if (!out) return false;

        double pad = 10.0;
        double viewW = width + 2 * pad, viewH = height + 2 * pad;

        out << R"(<?xml version="1.0" encoding="UTF-8"?>)" << "\n";
        out << R"(<svg xmlns="http://www.w3.org/2000/svg" width=")" << viewW
            << R"(" height=")" << viewH << R"(" viewBox=")" << (xmin - pad) << " " << (ymin - pad) << " " << viewW << " " << viewH << R"(">)" << "\n";

        out << R"(<polyline points=")";
        for (size_t i = 0; i < rect.size(); ++i) {
            out << rect[i].x << "," << rect[i].y << " ";
        }
        out << rect[0].x << "," << rect[0].y;
        out << R"(" fill="none" stroke="black" stroke-width="0.5"/>)" << "\n";

        for (const auto& l : lines) {
            out << R"(<line x1=")" << l.start.x << R"(" y1=")" << l.start.y
                << R"(" x2=")" << l.end.x << R"(" y2=")" << l.end.y
                << R"(" stroke="red" stroke-width="0.3"/>)" << "\n";
        }
        out << "</svg>\n";
        return true;
    }
};
