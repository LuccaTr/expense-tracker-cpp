#pragma once

#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include <sqlite3.h>

#include "expense.hpp"

// Stores expenses in SQLite. All queries use prepared statements with bound
// parameters, so user input is never concatenated into SQL.
class ExpenseRepository {
public:
    // Use ":memory:" for an in-memory database (tests).
    explicit ExpenseRepository(const std::string& path);

    Expense add(const Expense& e);
    std::vector<Expense> list(const std::string& month = "", const std::string& category = "") const;
    std::optional<Expense> get(std::int64_t id) const;
    bool remove(std::int64_t id);
    std::vector<CategoryTotal> summary_by_category(const std::string& month) const;
    std::int64_t total(const std::string& month) const;

private:
    struct DbCloser {
        void operator()(sqlite3* db) const { sqlite3_close(db); }
    };
    std::unique_ptr<sqlite3, DbCloser> db_;
    mutable std::mutex mutex_;
};
