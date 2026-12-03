#include "validation.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <regex>

const std::vector<std::string>& categories() {
    static const std::vector<std::string> list = {
        "alimentacao", "transporte", "moradia", "saude", "lazer", "educacao", "outros"};
    return list;
}

bool is_valid_month(const std::string& month) {
    static const std::regex re(R"(^\d{4}-(0[1-9]|1[0-2])$)");
    return std::regex_match(month, re);
}

bool is_valid_date(const std::string& date) {
    static const std::regex re(R"(^(\d{4})-(\d{2})-(\d{2})$)");
    std::smatch m;
    if (!std::regex_match(date, m, re)) return false;
    const int y = std::stoi(m[1]), mo = std::stoi(m[2]), d = std::stoi(m[3]);
    if (mo < 1 || mo > 12 || d < 1) return false;
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    const int max_day = (mo == 2 && leap) ? 29 : days[mo - 1];
    return d <= max_day;
}

Expense expense_from_json(const nlohmann::json& j) {
    if (!j.is_object()) throw ValidationError("body must be a JSON object");
    Expense e;

    if (!j.contains("description") || !j["description"].is_string())
        throw ValidationError("description is required");
    e.description = j["description"].get<std::string>();
    if (e.description.empty() || e.description.size() > 200)
        throw ValidationError("description must have between 1 and 200 characters");

    if (!j.contains("category") || !j["category"].is_string())
        throw ValidationError("category is required");
    e.category = j["category"].get<std::string>();
    const auto& cats = categories();
    if (std::find(cats.begin(), cats.end(), e.category) == cats.end())
        throw ValidationError("unknown category: " + e.category);

    // Accept either "amount_cents" (integer) or "amount" (decimal, e.g. 12.5)
    if (j.contains("amount_cents") && j["amount_cents"].is_number_integer()) {
        e.amount_cents = j["amount_cents"].get<std::int64_t>();
    } else if (j.contains("amount") && j["amount"].is_number()) {
        e.amount_cents = std::llround(j["amount"].get<double>() * 100);
    } else {
        throw ValidationError("amount is required");
    }
    if (e.amount_cents <= 0) throw ValidationError("amount must be greater than zero");
    if (e.amount_cents > 100'000'000) throw ValidationError("amount is too large");

    if (!j.contains("date") || !j["date"].is_string() || !is_valid_date(j["date"].get<std::string>()))
        throw ValidationError("date must be a valid YYYY-MM-DD date");
    e.date = j["date"].get<std::string>();
    return e;
}
