#include <gtest/gtest.h>

#include "validation.hpp"

using nlohmann::json;

TEST(Validation, Dates) {
    EXPECT_TRUE(is_valid_date("2026-12-03"));
    EXPECT_TRUE(is_valid_date("2024-02-29"));   // leap year
    EXPECT_FALSE(is_valid_date("2026-02-29"));  // not a leap year
    EXPECT_FALSE(is_valid_date("1900-02-29"));  // divisible by 100, not by 400
    EXPECT_TRUE(is_valid_date("2000-02-29"));   // divisible by 400
    EXPECT_FALSE(is_valid_date("2026-13-01"));
    EXPECT_FALSE(is_valid_date("2026-04-31"));
    EXPECT_FALSE(is_valid_date("03/12/2026"));
}

TEST(Validation, Months) {
    EXPECT_TRUE(is_valid_month("2026-12"));
    EXPECT_FALSE(is_valid_month("2026-00"));
    EXPECT_FALSE(is_valid_month("2026-1"));
    EXPECT_FALSE(is_valid_month("2026-12'; DROP TABLE expenses;--"));
}

TEST(Validation, ExpenseFromJson) {
    auto e = expense_from_json(
        {{"description", "Mercado"}, {"category", "alimentacao"}, {"amount", 10.1}, {"date", "2026-12-01"}});
    EXPECT_EQ(e.amount_cents, 1010);  // rounded correctly, not 1009
    EXPECT_EQ(e.category, "alimentacao");

    auto e2 = expense_from_json(
        {{"description", "Ônibus"}, {"category", "transporte"}, {"amount_cents", 450}, {"date", "2026-12-01"}});
    EXPECT_EQ(e2.amount_cents, 450);
}

TEST(Validation, RejectsInvalidExpense) {
    json ok = {{"description", "x"}, {"category", "lazer"}, {"amount", 5}, {"date", "2026-12-01"}};
    EXPECT_NO_THROW(expense_from_json(ok));

    auto with = [&](const char* key, json value) {
        json j = ok;
        j[key] = value;
        return j;
    };
    EXPECT_THROW(expense_from_json(with("description", "")), ValidationError);
    EXPECT_THROW(expense_from_json(with("category", "viagem")), ValidationError);
    EXPECT_THROW(expense_from_json(with("amount", 0)), ValidationError);
    EXPECT_THROW(expense_from_json(with("amount", -3)), ValidationError);
    EXPECT_THROW(expense_from_json(with("amount", "10")), ValidationError);
    EXPECT_THROW(expense_from_json(with("date", "2026-02-30")), ValidationError);
    EXPECT_THROW(expense_from_json(json::array()), ValidationError);
}
