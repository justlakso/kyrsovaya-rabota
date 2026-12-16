#include <iostream>
#include "../src/modules/individual/variant_mine.hpp"

using namespace TaskVariant;

int passed = 0;
int total = 0;

void check(const std::string& name, bool ok) {
    ++total;
    if (ok) ++passed;
    std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
}

void invalid(const std::string& name, const std::string& json) {
    check(name, !validate(parse(json)).empty());
}

void boundary(const std::string& weight, const std::string& category) {
    Input in = parse("{\"height_cm\":100,\"weight_kg\":" + weight + "}");
    check("BMI " + weight, validate(in).empty() && calculate(in).category == category);
}

int main() {
    Input in = parse(R"({"height_cm":175,"weight_kg":70})");
    Output out = calculate(in);
    check("standard BMI", validate(in).empty() && std::abs(out.bmi - 70.0 / 3.0625) < 1e-8);
    check("weight range", out.min_weight_kg == 56.65625 && out.upper_weight_limit_kg == 76.5625);
    boundary("18.49", u8"Недостаточная масса тела");
    boundary("18.50", u8"Нормальная масса тела");
    boundary("24.99", u8"Нормальная масса тела");
    boundary("25.00", u8"Избыточная масса тела");
    boundary("29.99", u8"Избыточная масса тела");
    boundary("30.00", u8"Ожирение");
    Input reversed = parse(R"({"weight_kg":70.5,"height_cm":1.75e2})");
    check("reordered keys and exponent", reversed.height_cm == 175 && reversed.weight_kg == 70.5);
    invalid("zero height", R"({"height_cm":0,"weight_kg":70})");
    invalid("zero weight", R"({"height_cm":175,"weight_kg":0})");
    invalid("negative height", R"({"height_cm":-175,"weight_kg":70})");
    invalid("negative weight", R"({"height_cm":175,"weight_kg":-70})");
    invalid("missing height", R"({"weight_kg":70})");
    invalid("missing weight", R"({"height_cm":175})");
    invalid("empty object", "{}");
    invalid("weight as string", R"({"height_cm":175,"weight_kg":"70"})");
    invalid("null weight", R"({"height_cm":175,"weight_kg":null})");
    invalid("out-of-range exponent", R"({"height_cm":175,"weight_kg":1e999})");
    invalid("trailing comma", R"({"height_cm":175,"weight_kg":70,})");
    std::cout << passed << "/" << total << " passed\n";
    return passed == total ? 0 : 1;
}
