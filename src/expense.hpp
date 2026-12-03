#pragma once

#include <cstdint>
#include <string>

#include <nlohmann/json.hpp>

// Money is stored as an integer number of cents to avoid floating point
// rounding errors (0.1 + 0.2 != 0.3).
struct Expense {
    std::int64_t id = 0;
    std::string description;
    std::string category;
    std::int64_t amount_cents = 0;
    std::string date;  // YYYY-MM-DD
};

inline void to_json(nlohmann::json& j, const Expense& e) {
    j = nlohmann::json{{"id", e.id},
                       {"description", e.description},
                       {"category", e.category},
                       {"amount_cents", e.amount_cents},
                       {"date", e.date}};
}

struct CategoryTotal {
    std::string category;
    std::int64_t total_cents = 0;
    std::int64_t count = 0;
};

inline void to_json(nlohmann::json& j, const CategoryTotal& c) {
    j = nlohmann::json{{"category", c.category}, {"total_cents", c.total_cents}, {"count", c.count}};
}
