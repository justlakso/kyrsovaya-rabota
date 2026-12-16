#pragma once

#include <cmath>
#include <regex>
#include <stdexcept>
#include <string>
#include "../../json.hpp"

namespace TaskVariant {

    struct Input {
        double height_cm = 0.0;
        double weight_kg = 0.0;
    };

    struct Output {
        double bmi;
        std::string category;
        double min_weight_kg;
        double upper_weight_limit_kg;
    };

    inline Input parse(const std::string& body) {
        if (body.size() > 1024)
            return {};

        static const std::string number = R"(-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)";
        static const std::string field = R"rx("(height_cm|weight_kg)"\s*:\s*()rx" + number + ")";
        static const std::regex object("^\\s*\\{\\s*" + field + "\\s*,\\s*" + field + "\\s*\\}\\s*$");

        std::smatch fields;
        if (!std::regex_match(body, fields, object) || fields[1] == fields[3])
            return {};

        try {
            double first = std::stod(fields[2].str());
            double second = std::stod(fields[4].str());
            if (fields[1] == "height_cm")
                return {first, second};
            return {second, first};
        } catch (const std::out_of_range&) {
            return {};
        }
    }

    inline std::string validate(const Input& in) {
        if (in.height_cm <= 0.0 || in.weight_kg <= 0.0)
            return u8"Укажите рост в сантиметрах и массу в килограммах. Оба значения должны быть числами больше нуля.";

        double height_m = in.height_cm / 100.0;
        double height_squared = height_m * height_m;
        if (height_squared == 0.0 || !std::isfinite(30.0 * height_squared)
            || !std::isfinite(in.weight_kg / height_squared))
            return u8"Рост или масса выходят за допустимый диапазон расчёта.";

        return "";
    }

    inline Output calculate(const Input& in) {
        const double normal_bmi = 18.5;
        const double overweight_bmi = 25.0;
        const double obesity_bmi = 30.0;

        double height_m = in.height_cm / 100.0;
        double height_squared = height_m * height_m;
        double bmi = in.weight_kg / height_squared;
        std::string category;

        if (in.weight_kg < normal_bmi * height_squared)
            category = u8"Недостаточная масса тела";
        else if (in.weight_kg < overweight_bmi * height_squared)
            category = u8"Нормальная масса тела";
        else if (in.weight_kg < obesity_bmi * height_squared)
            category = u8"Избыточная масса тела";
        else
            category = u8"Ожирение";

        return {bmi, category, normal_bmi * height_squared, overweight_bmi * height_squared};
    }

    inline std::string to_json(const Output& out) {
        JObj result;
        result.num("bmi", out.bmi);
        result.str("category", out.category);
        result.num("min_weight_kg", out.min_weight_kg);
        result.num("upper_weight_limit_kg", out.upper_weight_limit_kg);
        return result.str();
    }
}
