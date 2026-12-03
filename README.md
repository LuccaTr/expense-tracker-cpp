# expense-tracker-cpp

A fullstack personal expense tracker with a **C++17 + SQLite backend** and a
**plain HTML + JavaScript + Tailwind CSS** frontend.

![Screenshot](docs/screenshot.png)

## Features

- Add and delete expenses with description, amount, date and category
- Filter by month
- Monthly summary: total and spending per category (amount, count and percentage)
- Currency formatting with `Intl.NumberFormat`
- Unit tests with GoogleTest and CI on GitHub Actions

## Technical decisions

- **Money in cents (`int64`)**: amounts are stored as integers to avoid floating-point
  rounding errors (`0.1 + 0.2 != 0.3`).
- **Prepared statements**: every query uses parameters (`?`), so user input never becomes
  part of the SQL. There's a test that attempts a SQL injection.
- **RAII**: the SQLite connection (`std::unique_ptr` with a custom deleter) and statements
  are released automatically, even when an exception is thrown.
- **Real date validation**: `2026-02-30` is rejected and leap years are handled.
- **Thread safety**: cpp-httplib serves requests on multiple threads, so database access
  is guarded by a `std::mutex`.
- **Unexpected errors become a JSON 500** instead of crashing the server.
- The logic (validation + repository) lives in a library separate from the HTTP server,
  so tests run against an in-memory SQLite database (`:memory:`).

## Stack

- **C++17**, CMake, SQLite3
- [cpp-httplib](https://github.com/yhirose/cpp-httplib), [nlohmann/json](https://github.com/nlohmann/json), [GoogleTest](https://github.com/google/googletest)
- Frontend: HTML, vanilla JavaScript, Tailwind CSS

## Running

Requirements: g++ 9+ (or clang 10+), CMake 3.24+ and the SQLite development library
(`sudo apt install libsqlite3-dev` on Ubuntu/Debian). The other dependencies are fetched
by CMake.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/expense_server
```

Open http://localhost:8080.

| Variable | Default | Description |
|---|---|---|
| `PORT` | `8080` | HTTP port |
| `DB_PATH` | `expenses.db` | SQLite database file |
| `PUBLIC_DIR` | `public` | Folder with the frontend files |

With Docker:

```bash
docker build -t expense-tracker-cpp .
docker run -p 8080:8080 -v expenses-data:/data expense-tracker-cpp
```

## Tests

```bash
ctest --test-dir build --output-on-failure
```

## API

| Method | Route | Description |
|---|---|---|
| `GET` | `/health` | Health check |
| `GET` | `/api/categories` | Valid categories |
| `GET` | `/api/expenses?month=YYYY-MM&category=` | List expenses |
| `POST` | `/api/expenses` | Create an expense |
| `GET` | `/api/expenses/{id}` | Get an expense |
| `DELETE` | `/api/expenses/{id}` | Delete an expense |
| `GET` | `/api/summary?month=YYYY-MM` | Total and per-category totals |

```bash
curl -X POST localhost:8080/api/expenses \
  -H "Content-Type: application/json" \
  -d '{"description": "Groceries", "category": "alimentacao", "amount": 89.90, "date": "2026-12-03"}'

curl "localhost:8080/api/summary?month=2026-12"
```

The amount can be sent as `amount` (decimal) or `amount_cents` (integer).

## Layout

```
src/
├── expense.hpp               # structs and JSON serialization
├── validation.hpp/.cpp       # input validation (dates, categories, amounts)
├── expense_repository.hpp/.cpp  # SQLite access
└── main.cpp                  # HTTP routes
tests/                        # GoogleTest
public/                       # frontend (index.html, app.js, app.css)
```

To change the styles: `npm install && npm run watch:css`.
