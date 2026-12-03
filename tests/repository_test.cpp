#include <gtest/gtest.h>

#include "expense_repository.hpp"

namespace {
Expense make(const std::string& desc, const std::string& cat, std::int64_t cents, const std::string& date) {
    return Expense{0, desc, cat, cents, date};
}
}  // namespace

class RepositoryTest : public ::testing::Test {
protected:
    ExpenseRepository repo{":memory:"};

    void SetUp() override {
        repo.add(make("Groceries", "food", 25000, "2026-11-05"));
        repo.add(make("Rent", "housing", 150000, "2026-12-01"));
        repo.add(make("Restaurant", "food", 8990, "2026-12-02"));
        repo.add(make("Taxi", "transport", 2350, "2026-12-03"));
    }
};

TEST_F(RepositoryTest, AddAndGet) {
    auto e = repo.add(make("Cinema", "leisure", 4000, "2026-12-04"));
    EXPECT_EQ(e.id, 5);
    auto found = repo.get(5);
    ASSERT_TRUE(found);
    EXPECT_EQ(found->description, "Cinema");
    EXPECT_EQ(found->amount_cents, 4000);
    EXPECT_FALSE(repo.get(999));
}

TEST_F(RepositoryTest, ListIsNewestFirst) {
    auto all = repo.list();
    ASSERT_EQ(all.size(), 4u);
    EXPECT_EQ(all.front().description, "Taxi");
    EXPECT_EQ(all.back().description, "Groceries");
}

TEST_F(RepositoryTest, FilterByMonthAndCategory) {
    EXPECT_EQ(repo.list("2026-12").size(), 3u);
    EXPECT_EQ(repo.list("2026-11").size(), 1u);
    EXPECT_EQ(repo.list("", "food").size(), 2u);
    EXPECT_EQ(repo.list("2026-12", "food").size(), 1u);
}

TEST_F(RepositoryTest, SummaryAndTotal) {
    EXPECT_EQ(repo.total("2026-12"), 150000 + 8990 + 2350);
    EXPECT_EQ(repo.total(""), 25000 + 150000 + 8990 + 2350);
    EXPECT_EQ(repo.total("2020-01"), 0);

    auto summary = repo.summary_by_category("2026-12");
    ASSERT_EQ(summary.size(), 3u);
    EXPECT_EQ(summary[0].category, "housing");  // biggest first
    EXPECT_EQ(summary[0].total_cents, 150000);
}

TEST_F(RepositoryTest, Remove) {
    EXPECT_TRUE(repo.remove(1));
    EXPECT_FALSE(repo.remove(1));
    EXPECT_EQ(repo.list().size(), 3u);
}

TEST_F(RepositoryTest, InputIsNotInterpretedAsSql) {
    repo.add(make("'); DROP TABLE expenses; --", "other", 100, "2026-12-05"));
    EXPECT_EQ(repo.list().size(), 5u);
    EXPECT_EQ(repo.list("", "' OR '1'='1").size(), 0u);
}
