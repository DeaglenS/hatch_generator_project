#pragma once
#include <vector>
#include "../entities/Line2.h"
#include "../entities/Point2.h"
#include "../models/HatchConfig.h"

class IHatchGenerator {
public:
    virtual ~IHatchGenerator() = default;

    virtual std::vector<Line2> generate(const std::vector<Point2>& contour, const HatchConfig& cfg) = 0;
};
