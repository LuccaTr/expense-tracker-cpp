#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "expense.hpp"

struct ValidationError : std::invalid_argument {
    using std::invalid_argument::invalid_argument;
};

const std::vector<std::string>& categories();

bool is_valid_date(const std::string& date);   // YYYY-MM-DD, real calendar date
bool is_valid_month(const std::string& month); // YYYY-MM

// Builds an Expense from the request body. Throws ValidationError.
Expense expense_from_json(const nlohmann::json& j);
