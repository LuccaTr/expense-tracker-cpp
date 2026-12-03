#include "expense_repository.hpp"

#include <stdexcept>

namespace {

// RAII wrapper around sqlite3_stmt: finalizes the statement automatically.
class Statement {
public:
    Statement(sqlite3* db, const char* sql) : db_(db) {
        if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK)
            throw std::runtime_error(std::string("SQL prepare failed: ") + sqlite3_errmsg(db));
    }
    ~Statement() { sqlite3_finalize(stmt_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    void bind(int idx, const std::string& v) {
        sqlite3_bind_text(stmt_, idx, v.c_str(), -1, SQLITE_TRANSIENT);
    }
    void bind(int idx, std::int64_t v) { sqlite3_bind_int64(stmt_, idx, v); }

    // Returns true while there are rows to read.
    bool step() {
        const int rc = sqlite3_step(stmt_);
        if (rc == SQLITE_ROW) return true;
        if (rc == SQLITE_DONE) return false;
        throw std::runtime_error(std::string("SQL step failed: ") + sqlite3_errmsg(db_));
    }

    std::int64_t int64(int col) const { return sqlite3_column_int64(stmt_, col); }
    std::string text(int col) const {
        const auto* p = sqlite3_column_text(stmt_, col);
        return p ? reinterpret_cast<const char*>(p) : "";
    }

private:
    sqlite3* db_;
    sqlite3_stmt* stmt_ = nullptr;
};

Expense read_expense(const Statement& s) {
    return Expense{s.int64(0), s.text(1), s.text(2), s.int64(3), s.text(4)};
}

}  // namespace

ExpenseRepository::ExpenseRepository(const std::string& path) {
    sqlite3* raw = nullptr;
    if (sqlite3_open(path.c_str(), &raw) != SQLITE_OK) {
        std::string msg = raw ? sqlite3_errmsg(raw) : "unknown error";
        sqlite3_close(raw);
        throw std::runtime_error("cannot open database: " + msg);
    }
    db_.reset(raw);
    const char* schema = R"(
        PRAGMA journal_mode = WAL;
        CREATE TABLE IF NOT EXISTS expenses (
            id           INTEGER PRIMARY KEY AUTOINCREMENT,
            description  TEXT    NOT NULL,
            category     TEXT    NOT NULL,
            amount_cents INTEGER NOT NULL CHECK (amount_cents > 0),
            date         TEXT    NOT NULL
        );
        CREATE INDEX IF NOT EXISTS idx_expenses_date ON expenses(date);
    )";
    char* err = nullptr;
    if (sqlite3_exec(db_.get(), schema, nullptr, nullptr, &err) != SQLITE_OK) {
        std::string msg = err ? err : "unknown error";
        sqlite3_free(err);
        throw std::runtime_error("cannot create schema: " + msg);
    }
}

Expense ExpenseRepository::add(const Expense& e) {
    std::lock_guard lock(mutex_);
    Statement s(db_.get(),
                "INSERT INTO expenses (description, category, amount_cents, date) VALUES (?, ?, ?, ?)");
    s.bind(1, e.description);
    s.bind(2, e.category);
    s.bind(3, e.amount_cents);
    s.bind(4, e.date);
    s.step();
    Expense created = e;
    created.id = sqlite3_last_insert_rowid(db_.get());
    return created;
}

std::vector<Expense> ExpenseRepository::list(const std::string& month,
                                             const std::string& category) const {
    std::lock_guard lock(mutex_);
    // Empty filters match everything: (? = '' OR column = ?)
    Statement s(db_.get(), R"(
        SELECT id, description, category, amount_cents, date FROM expenses
        WHERE (?1 = '' OR substr(date, 1, 7) = ?1)
          AND (?2 = '' OR category = ?2)
        ORDER BY date DESC, id DESC)");
    s.bind(1, month);
    s.bind(2, category);
    std::vector<Expense> out;
    while (s.step()) out.push_back(read_expense(s));
    return out;
}

std::optional<Expense> ExpenseRepository::get(std::int64_t id) const {
    std::lock_guard lock(mutex_);
    Statement s(db_.get(), "SELECT id, description, category, amount_cents, date FROM expenses WHERE id = ?");
    s.bind(1, id);
    if (s.step()) return read_expense(s);
    return std::nullopt;
}

bool ExpenseRepository::remove(std::int64_t id) {
    std::lock_guard lock(mutex_);
    Statement s(db_.get(), "DELETE FROM expenses WHERE id = ?");
    s.bind(1, id);
    s.step();
    return sqlite3_changes(db_.get()) > 0;
}

std::vector<CategoryTotal> ExpenseRepository::summary_by_category(const std::string& month) const {
    std::lock_guard lock(mutex_);
    Statement s(db_.get(), R"(
        SELECT category, SUM(amount_cents), COUNT(*) FROM expenses
        WHERE (?1 = '' OR substr(date, 1, 7) = ?1)
        GROUP BY category ORDER BY SUM(amount_cents) DESC)");
    s.bind(1, month);
    std::vector<CategoryTotal> out;
    while (s.step()) out.push_back({s.text(0), s.int64(1), s.int64(2)});
    return out;
}

std::int64_t ExpenseRepository::total(const std::string& month) const {
    std::lock_guard lock(mutex_);
    Statement s(db_.get(),
                "SELECT COALESCE(SUM(amount_cents), 0) FROM expenses WHERE (?1 = '' OR substr(date, 1, 7) = ?1)");
    s.bind(1, month);
    s.step();
    return s.int64(0);
}
