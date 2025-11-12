#include <cassert>
#include <vector>
#include <cmath>
#include "../domain/entities/Point2.h"
#include "../domain/entities/Line2.h"
#include "../domain/models/HatchConfig.h"
#include "../application/services/HatchGeneratorService.h"

static bool nearly_equal(double a, double b, double eps = 1e-6) {
    return std::abs(a - b) < eps;
}

int main() {
    HatchGeneratorService gen;

    std::vector<Point2> rect = {{0, 0}, {10, 0}, {10, 10}, {0, 10}};
    auto lines0 = gen.generate(rect, HatchConfig{0.0, 1.0});
    assert(lines0.size() >= 9 && lines0.size() <= 12);
    for (const auto& l : lines0) {
        assert(nearly_equal(l.start.y, l.end.y));
        assert(l.start.x >= 0.0 && l.end.x <= 10.0);
    }

    std::vector<Point2> poly = {
        {0, 0}, {6, 0}, {6, 3}, {10, 3}, {5, 8}, {0, 3}
    };
    auto lines1 = gen.generate(poly, HatchConfig{45.0, 1.0});
    assert(!lines1.empty());
    double xmin = 0, ymin = 0, xmax = 10, ymax = 8;
    for (const auto& l : lines1) {
        assert(l.start.x >= xmin - 1e-6 && l.start.x <= xmax + 1e-6);
        assert(l.end.x >= xmin - 1e-6 && l.end.x <= xmax + 1e-6);
        assert(l.start.y >= ymin - 1e-6 && l.start.y <= ymax + 1e-6);
        assert(l.end.y >= ymin - 1e-6 && l.end.y <= ymax + 1e-6);
    }
    return 0;
}
