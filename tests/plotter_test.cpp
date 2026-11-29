#include "factory.hpp"
#include "plotter.hpp"

#include <gmock/gmock.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <locale>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
// выделяем пути графика без сетки и служебных фигур SVG
std::vector<std::string> CurvePaths(const std::string& svg) {
    const std::regex pattern(R"SVG(<path class="svg-plot-line [^"]*" d="([^"]*)")SVG");
    std::vector<std::string> paths;
    for (auto it = std::sregex_iterator(svg.begin(), svg.end(), pattern);
         it != std::sregex_iterator(); ++it) {
        paths.push_back((*it)[1]);
    }
    return paths;
}

// читаем SVG как байты для проверки записи и повторяемости
std::string ReadFile(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    input.exceptions(std::ios::badbit);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

// создаём отдельную временную папку и удаляем её после теста
class PlotFileTest : public ::testing::Test {
protected:
    void SetUp() override {
        for (int i = 0; i < 1000; ++i) {
            directory = std::filesystem::temp_directory_path() /
                        ("function-fabric-plot-" + std::to_string(i));
            if (std::filesystem::create_directory(directory)) {
                owns_directory = true;
                return;
            }
        }
        FAIL() << "Cannot create temporary test directory";
    }
    void TearDown() override {
        std::error_code error;
        if (owns_directory) std::filesystem::remove_all(directory, error);
    }
    std::filesystem::path directory;
    bool owns_directory = false;
};

// проверяем число точек, равномерный шаг и точное включение концов
TEST(PlotSampleTest, SamplesUniformGridIncludingEndpoints) {
    FunctionFactory factory;
    const auto sample = Plotter{}.Sample(*factory.Create("power", 2), -2, 2, 5);
    ASSERT_EQ(sample.segments.size(), 1u);
    ASSERT_EQ(sample.segments[0].size(), 5u);
    const std::vector<double> values = {4, 1, 0, 1, 4};
    for (std::size_t i = 0; i < 5; ++i) {
        EXPECT_DOUBLE_EQ(sample.segments[0][i].x, -2 + static_cast<double>(i));
        EXPECT_DOUBLE_EQ(sample.segments[0][i].y, values[i]);
    }
    EXPECT_DOUBLE_EQ(sample.y_min, 0);
    EXPECT_DOUBLE_EQ(sample.y_max, 4);
}

// проверяем минимальную выборку из двух точек
TEST(PlotSampleTest, AcceptsTwoPoints) {
    FunctionFactory factory;
    const auto sample = Plotter{}.Sample(*factory.Create("ident"), 0.1, 0.7, 2);
    ASSERT_EQ(sample.segments[0].size(), 2u);
    EXPECT_DOUBLE_EQ(sample.segments[0].front().x, 0.1);
    EXPECT_DOUBLE_EQ(sample.segments[0].back().x, 0.7);
}

// вычисляем составное выражение через обычный интерфейс TFunction
TEST(PlotSampleTest, SamplesArithmeticExpression) {
    FunctionFactory factory;
    const auto expression = *factory.Create("power", 2) + *factory.Create("const", 1);
    const auto sample = Plotter{}.Sample(expression, -1, 1, 3);
    ASSERT_EQ(sample.segments[0].size(), 3u);
    EXPECT_DOUBLE_EQ(sample.segments[0][0].y, 2);
    EXPECT_DOUBLE_EQ(sample.segments[0][1].y, 1);
    EXPECT_DOUBLE_EQ(sample.segments[0][2].y, 2);
}

// разрываем график 1/x на бесконечности в нуле
TEST(PlotSampleTest, SplitsAtInfinity) {
    FunctionFactory factory;
    const auto sample = Plotter{}.Sample(*factory.Create("power", -1), -2, 2, 5);
    ASSERT_EQ(sample.segments.size(), 2u);
    EXPECT_EQ(sample.segments[0].size(), 2u);
    EXPECT_EQ(sample.segments[1].size(), 2u);
    EXPECT_DOUBLE_EQ(sample.segments[0].back().x, -1);
    EXPECT_DOUBLE_EQ(sample.segments[1].front().x, 1);
    EXPECT_DOUBLE_EQ(sample.y_min, -1);
    EXPECT_DOUBLE_EQ(sample.y_max, 1);
}

// разрываем график при NaN внутри отрезка
TEST(PlotSampleTest, SplitsAtNaN) {
    FunctionFactory factory;
    const auto* x = factory.Create("ident");
    const auto expression = *x / *x;
    const auto sample = Plotter{}.Sample(expression, -2, 2, 5);
    ASSERT_EQ(sample.segments.size(), 2u);
    EXPECT_DOUBLE_EQ(sample.y_min, 1);
    EXPECT_DOUBLE_EQ(sample.y_max, 1);
}

// исключаем отрицательные аргументы квадратного корня
TEST(PlotSampleTest, SkipsConsecutiveInvalidPoints) {
    FunctionFactory factory;
    const auto sample = Plotter{}.Sample(*factory.Create("power", 0.5), -2, 2, 5);
    ASSERT_EQ(sample.segments.size(), 1u);
    ASSERT_EQ(sample.segments[0].size(), 3u);
    EXPECT_DOUBLE_EQ(sample.segments[0].front().x, 0);
    EXPECT_DOUBLE_EQ(sample.y_min, 0);
    EXPECT_DOUBLE_EQ(sample.y_max, std::sqrt(2.0));
}

// разрываем график при превышении порога даже без бесконечных значений
TEST(PlotSampleTest, SplitsAtThresholdAndKeepsBoundaryValues) {
    FunctionFactory factory;
    const auto* function = factory.Create("polynomial", {4, 0, -1});
    const auto sample = Plotter{}.Sample(*function, -2, 2, 5, 3);
    ASSERT_EQ(sample.segments.size(), 2u);
    EXPECT_DOUBLE_EQ(sample.segments[0].back().y, 3);
    EXPECT_DOUBLE_EQ(sample.segments[1].front().y, 3);
    EXPECT_DOUBLE_EQ(sample.y_min, 0);
    EXPECT_DOUBLE_EQ(sample.y_max, 3);
}

// применяем порог к модулю отрицательных значений
TEST(PlotSampleTest, AppliesThresholdToAbsoluteValue) {
    FunctionFactory factory;
    const auto sample = Plotter{}.Sample(*factory.Create("ident"), -2, 2, 5, 1);
    ASSERT_EQ(sample.segments.size(), 1u);
    ASSERT_EQ(sample.segments[0].size(), 3u);
    EXPECT_DOUBLE_EQ(sample.y_min, -1);
    EXPECT_DOUBLE_EQ(sample.y_max, 1);
}

// сохраняем выборку с единственной допустимой точкой
TEST(PlotSampleTest, KeepsSingleValidPoint) {
    FunctionFactory factory;
    const auto sample = Plotter{}.Sample(*factory.Create("power", 2), -1, 1, 3, 0.5);
    ASSERT_EQ(sample.segments.size(), 1u);
    ASSERT_EQ(sample.segments[0].size(), 1u);
    EXPECT_DOUBLE_EQ(sample.segments[0][0].x, 0);
}

// отклоняем выборки без допустимых значений
TEST(PlotSampleTest, RejectsEmptyValidRange) {
    FunctionFactory factory;
    const Plotter plotter;
    EXPECT_THROW(plotter.Sample(*factory.Create("power", 0.5), -2, -1, 5), std::logic_error);
    EXPECT_THROW(plotter.Sample(*factory.Create("exp"), 1000, 1001, 5), std::logic_error);
    EXPECT_THROW(plotter.Sample(*factory.Create("const", 5), 0, 1, 5, 4), std::logic_error);
}

// отклоняем неверные границы, число точек и порог
TEST(PlotSampleTest, RejectsInvalidParameters) {
    FunctionFactory factory;
    const auto* f = factory.Create("ident");
    const Plotter plotter;
    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    EXPECT_THROW(plotter.Sample(*f, 1, 1, 5), std::invalid_argument);
    EXPECT_THROW(plotter.Sample(*f, 2, 1, 5), std::invalid_argument);
    for (double value : {infinity, -infinity, nan}) {
        EXPECT_THROW(plotter.Sample(*f, value, 1, 5), std::invalid_argument);
        EXPECT_THROW(plotter.Sample(*f, 0, value, 5), std::invalid_argument);
    }
    for (std::size_t count : {0u, 1u}) {
        EXPECT_THROW(plotter.Sample(*f, 0, 1, count), std::invalid_argument);
    }
    for (double threshold : {0.0, -1.0, infinity, nan}) {
        EXPECT_THROW(plotter.Sample(*f, 0, 1, 5, threshold), std::invalid_argument);
    }
}

// проверяем крайние конечные значения без переполнения осей
TEST(PlotRenderTest, HandlesExtremeFiniteRanges) {
    FunctionFactory factory;
    const double largest = std::numeric_limits<double>::max();
    const Plotter plotter;
    const auto sample = plotter.Sample(*factory.Create("ident"), -largest, largest, 3, largest);
    ASSERT_EQ(sample.segments[0].size(), 3u);
    EXPECT_DOUBLE_EQ(sample.segments[0][1].x, 0);
    const auto svg = plotter.RenderSvg(sample);
    EXPECT_THAT(svg, ::testing::Not(::testing::ContainsRegex(R"(\b(nan|inf)\b)")));
}

// проверяем отдельные пути SVG без линии через разрыв
TEST(PlotRenderTest, DrawsSeparatePathsOnEachSideOfGap) {
    FunctionFactory factory;
    const Plotter plotter;
    const auto sample = plotter.Sample(*factory.Create("power", -1), -2, 2, 9);
    const auto paths = CurvePaths(plotter.RenderSvg(sample));
    ASSERT_EQ(paths.size(), 2u);
    for (const auto& path : paths) {
        std::istringstream points(path);
        points.imbue(std::locale::classic());
        char command;
        points >> command;
        ASSERT_EQ(command, 'M');
        double min_x = 640;
        double max_x = 0;
        double x, y;
        int count = 0;
        while (points >> x >> y) {
            min_x = std::min(min_x, x);
            max_x = std::max(max_x, x);
            ++count;
        }
        EXPECT_GE(count, 2);
        EXPECT_TRUE(max_x < 320 || min_x > 320);
    }
}

// отображаем постоянную функцию без деления на ноль при масштабировании
TEST(PlotRenderTest, RendersConstantFunction) {
    FunctionFactory factory;
    const Plotter plotter;
    const auto svg = plotter.RenderSvg(plotter.Sample(*factory.Create("const", 5), -1, 1, 3));
    EXPECT_EQ(CurvePaths(svg).size(), 1u);
    EXPECT_THAT(svg, ::testing::Not(::testing::ContainsRegex(R"(\b(nan|inf)\b)")));
}

// отмечаем одиночную допустимую точку маркером
TEST(PlotRenderTest, RendersIsolatedPointWithMarker) {
    FunctionFactory factory;
    const Plotter plotter;
    const auto svg = plotter.RenderSvg(plotter.Sample(*factory.Create("power", 2), -1, 1, 3, 0.5));
    EXPECT_THAT(svg, ::testing::HasSubstr("<use"));
    EXPECT_THAT(svg, ::testing::HasSubstr("href=\"#svg-plot-marker0\""));
}

// проверяем применение размера, толщины, цвета и заголовка
TEST(PlotRenderTest, AppliesDrawingOptionsAndEscapesTitle) {
    FunctionFactory factory;
    const Plotter plotter;
    const auto sample = plotter.Sample(*factory.Create("ident"), -1, 1, 3);
    PlotOptions options;
    options.width = 320;
    options.height = 200;
    options.line_width = 2.5;
    options.colour = "#CC0000";
    options.title = "x < 2 & y > 1";
    const auto svg = plotter.RenderSvg(sample, options);
    EXPECT_THAT(svg, ::testing::HasSubstr("#CC0000"));
    EXPECT_THAT(svg, ::testing::HasSubstr("stroke-width:2.500000px"));
    EXPECT_THAT(svg, ::testing::HasSubstr("x &lt; 2 &amp; y > 1"));
    EXPECT_NE(svg, plotter.RenderSvg(sample));
    options.width = 400;
    EXPECT_NE(svg, plotter.RenderSvg(sample, options));
    options.width = 320;
    options.height = 300;
    EXPECT_NE(svg, plotter.RenderSvg(sample, options));
}

// проверяем повторяемость после отрисовки других графиков
TEST(PlotRenderTest, RepeatsIdenticalBytes) {
    FunctionFactory factory;
    const Plotter plotter;
    const auto sample = plotter.Sample(*factory.Create("power", 2), -2, 2, 100);
    const auto first = plotter.RenderSvg(sample);
    plotter.RenderSvg(plotter.Sample(*factory.Create("ident"), -1, 1, 2));
    EXPECT_EQ(first, Plotter{}.RenderSvg(sample));
}

class CommaPunctuation : public std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
    char do_thousands_sep() const override { return '_'; }
    std::string do_grouping() const override { return "\3"; }
};

// восстанавливаем глобальную локаль при выходе из тестового блока
class ScopedLocale {
public:
    explicit ScopedLocale(const std::locale& locale) : previous_(std::locale::global(locale)) {}
    ~ScopedLocale() { std::locale::global(previous_); }
private:
    std::locale previous_;
};

// сохраняем те же байты SVG при десятичной запятой в глобальной локали
TEST(PlotRenderTest, IgnoresGlobalNumberLocale) {
    FunctionFactory factory;
    const Plotter plotter;
    const auto sample = plotter.Sample(*factory.Create("power", 2), -1.5, 1.5, 7);
    const auto expected = plotter.RenderSvg(sample);
    const ScopedLocale locale(std::locale(std::locale::classic(), new CommaPunctuation));
    EXPECT_EQ(expected, plotter.RenderSvg(sample));
}

// отклоняем неверные параметры отрисовки
TEST(PlotRenderTest, RejectsInvalidDrawingOptions) {
    FunctionFactory factory;
    const Plotter plotter;
    const auto sample = plotter.Sample(*factory.Create("ident"), 0, 1, 2);
    for (int size : {0, -1, 10001}) {
        PlotOptions options;
        options.width = size;
        EXPECT_THROW(plotter.RenderSvg(sample, options), std::invalid_argument);
        options = {};
        options.height = size;
        EXPECT_THROW(plotter.RenderSvg(sample, options), std::invalid_argument);
    }
    for (double width : {0.0, -1.0, 1001.0, std::numeric_limits<double>::infinity(),
                         std::numeric_limits<double>::quiet_NaN()}) {
        PlotOptions options;
        options.line_width = width;
        EXPECT_THROW(plotter.RenderSvg(sample, options), std::invalid_argument);
    }
    for (const auto* colour : {"", "red", "#FFFFF", "#GG0000"}) {
        PlotOptions options;
        options.colour = colour;
        EXPECT_THROW(plotter.RenderSvg(sample, options), std::invalid_argument);
    }
}

// отклоняем пустую или повреждённую выборку перед отрисовкой
TEST(PlotRenderTest, RejectsInvalidSample) {
    const Plotter plotter;
    EXPECT_THROW(plotter.RenderSvg({0, 1, 0, 1, {}}), std::logic_error);
    EXPECT_THROW(plotter.RenderSvg({0, 1, 0, 1, {{}}}), std::invalid_argument);
    EXPECT_THROW(plotter.RenderSvg({0, 1, 0, 1, {{{2, 0}}}}), std::invalid_argument);
    EXPECT_THROW(plotter.RenderSvg({0, 1, 1, 0, {{{0, 0}}}}), std::invalid_argument);
}

// сохраняем одинаковый SVG в файлы с разными именами
TEST_F(PlotFileTest, WritesDeterministicBytesWithoutFilename) {
    FunctionFactory factory;
    const Plotter plotter;
    const auto* f = factory.Create("power", 2);
    const auto first = directory / "first.svg";
    const auto second = directory / "second.svg";
    plotter.PlotSvg(*f, -2, 2, 31, first.string());
    plotter.PlotSvg(*f, -2, 2, 31, second.string());
    const auto svg = ReadFile(first);
    EXPECT_EQ(svg, ReadFile(second));
    EXPECT_EQ(svg, plotter.RenderSvg(plotter.Sample(*f, -2, 2, 31)));
    EXPECT_THAT(svg, ::testing::StartsWith("<?xml"));
    EXPECT_THAT(svg, ::testing::EndsWith("</svg>"));
    EXPECT_THAT(svg, ::testing::Not(::testing::HasSubstr(directory.string())));
}

// не создаём файл, если в выборке нет допустимых значений
TEST_F(PlotFileTest, DoesNotCreateFileForInvalidSample) {
    FunctionFactory factory;
    const auto path = directory / "empty.svg";
    EXPECT_THROW(Plotter{}.PlotSvg(*factory.Create("power", 0.5), -2, -1, 5, path.string()),
                 std::logic_error);
    EXPECT_FALSE(std::filesystem::exists(path));
}

// сообщаем об ошибке записи вместо молчаливого успеха
TEST_F(PlotFileTest, ReportsFileWriteErrors) {
    FunctionFactory factory;
    const auto* f = factory.Create("ident");
    EXPECT_THROW(Plotter{}.PlotSvg(*f, 0, 1, 2, directory.string()), std::ios_base::failure);
}
}
