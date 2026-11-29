#pragma once

#include "function.hpp"

#include <cstddef>
#include <string>
#include <vector>

struct PlotPoint {
    double x;
    double y;
};

struct PlotSample {
    double x_min;
    double x_max;
    double y_min;
    double y_max;
    std::vector<std::vector<PlotPoint>> segments;
};

struct PlotOptions {
    int width = 640;
    int height = 400;
    double line_width = 1.5;
    std::string colour = "#0073E6";
    std::string title = "f(x)";
};

class Plotter {
public:
    // вычисляем точки и разделяем их на непрерывные участки
    PlotSample Sample(const TFunction& function, double a, double b,
                      std::size_t count, double threshold = 1e6) const;

    // строим SVG по готовой выборке без повторного вычисления функции
    std::string RenderSvg(const PlotSample& sample, const PlotOptions& options = {}) const;

    // вычисляем выборку и сохраняем SVG в файл
    void PlotSvg(const TFunction& function, double a, double b, std::size_t count,
                 const std::string& filename, double threshold = 1e6,
                 const PlotOptions& options = {}) const;
};
