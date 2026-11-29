#include "plotter.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>

#include "plot.h"

namespace {
void ValidateInterval(double a, double b) {
    if (!std::isfinite(a) || !std::isfinite(b) || a >= b) {
        throw std::invalid_argument("Plot interval must be finite with a < b");
    }
}

void ValidateOptions(const PlotOptions& options) {
    if (options.width <= 0 || options.width > 10000 ||
        options.height <= 0 || options.height > 10000 ||
        !std::isfinite(options.line_width) || options.line_width <= 0 ||
        options.line_width > 1000) {
        throw std::invalid_argument("Invalid plot dimensions or line width");
    }
    const auto& colour = options.colour;
    if (colour.size() != 7 || colour[0] != '#' ||
        colour.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) {
        throw std::invalid_argument("Plot colour must have the form #RRGGBB");
    }
}

std::string Label(double value) {
    std::ostringstream output;
    output.imbue(std::locale::classic());
    output << std::setprecision(6) << value;
    return output.str();
}

// переводим значения в диапазон 0..1 без переполнения разности границ
double UnitPosition(double value, double low, double high) {
    const double span = high - low;
    if (std::isfinite(span)) {
        return (value - low) / span;
    }
    return (value / 2 - low / 2) / (high / 2 - low / 2);
}

void ValidateSample(const PlotSample& sample) {
    ValidateInterval(sample.x_min, sample.x_max);
    if (!std::isfinite(sample.y_min) || !std::isfinite(sample.y_max) ||
        sample.y_min > sample.y_max) {
        throw std::invalid_argument("Invalid sample Y range");
    }
    bool has_point = false;
    double previous_x = sample.x_min;
    for (const auto& segment : sample.segments) {
        if (segment.empty()) {
            throw std::invalid_argument("Sample segments must not be empty");
        }
        for (const auto& point : segment) {
            if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
                point.x < previous_x || point.x > sample.x_max ||
                point.y < sample.y_min || point.y > sample.y_max) {
                throw std::invalid_argument("Invalid sample point");
            }
            has_point = true;
            previous_x = point.x;
        }
    }
    if (!has_point) {
        throw std::logic_error("No valid points to plot");
    }
}
}

PlotSample Plotter::Sample(const TFunction& function, double a, double b,
                           std::size_t count, double threshold) const {
    ValidateInterval(a, b);
    if (count < 2 || !std::isfinite(threshold) || threshold <= 0) {
        throw std::invalid_argument("Expected at least two points and a finite positive threshold");
    }
    PlotSample sample{a, b, std::numeric_limits<double>::infinity(),
                      -std::numeric_limits<double>::infinity(), {}};
    bool new_segment = true;
    for (std::size_t i = 0; i < count; ++i) {
        // включаем концы отрезка точно, промежуточные точки распределяем равномерно
        const double t = static_cast<double>(i) / static_cast<double>(count - 1);
        const double x = i == 0 ? a : (i == count - 1 ? b : (1 - t) * a + t * b);
        const double y = function(x);
        if (!std::isfinite(y) || std::abs(y) > threshold) {
            // начинаем новый участок после недопустимой точки
            new_segment = true;
            continue;
        }
        if (new_segment) {
            sample.segments.emplace_back();
            new_segment = false;
        }
        sample.segments.back().push_back({x, y});
        sample.y_min = std::min(sample.y_min, y);
        sample.y_max = std::max(sample.y_max, y);
    }
    if (sample.segments.empty()) {
        throw std::logic_error("No valid points to plot");
    }
    return sample;
}

std::string Plotter::RenderSvg(const PlotSample& sample, const PlotOptions& options) const {
    ValidateOptions(options);
    ValidateSample(sample);
    double y_low = sample.y_min;
    double y_high = sample.y_max;
    if (y_low == y_high) {
        // расширяем ось Y для постоянной функции
        const double padding = std::max(1.0, std::abs(y_low) * 0.05);
        if (std::isfinite(y_low - padding)) y_low -= padding;
        if (std::isfinite(y_high + padding)) y_high += padding;
    }

    signalsmith::plot::Plot2D plot(options.width, options.height);
    plot.x.range([&sample](double x) { return UnitPosition(x, sample.x_min, sample.x_max); });
    plot.y.range([y_low, y_high](double y) { return UnitPosition(y, y_low, y_high); });
    plot.x.major(sample.x_min, Label(sample.x_min)).major(sample.x_max, Label(sample.x_max));
    plot.y.major(y_low, Label(y_low)).major(y_high, Label(y_high));
    plot.x.label("x");
    plot.y.label("f(x)");
    plot.title(options.title);

    // передаём участки отдельными линиями с одинаковым стилем
    for (const auto& segment : sample.segments) {
        auto& line = plot.line(0);
        for (const auto& point : segment) {
            line.add(point.x, point.y);
        }
        if (segment.size() == 1) {
            line.marker(segment.front().x, segment.front().y, 0);
        }
    }
    signalsmith::plot::PlotStyle style;
    style.colours = {options.colour};
    style.lineWidth = options.line_width;
    style.precision = 1000;

    // фиксируем локаль и формат чисел для повторяемого вывода
    std::ostringstream output;
    output.imbue(std::locale::classic());
    output << std::fixed << std::setprecision(6);
    plot.write(output, style);
    return output.str();
}

void Plotter::PlotSvg(const TFunction& function, double a, double b, std::size_t count,
                     const std::string& filename, double threshold,
                     const PlotOptions& options) const {
    const auto svg = RenderSvg(Sample(function, a, b, count, threshold), options);
    // записываем готовый SVG и проверяем ошибки файловой системы
    std::ofstream output;
    output.exceptions(std::ios::failbit | std::ios::badbit);
    output.open(filename, std::ios::binary | std::ios::trunc);
    output << svg;
    output.close();
}
