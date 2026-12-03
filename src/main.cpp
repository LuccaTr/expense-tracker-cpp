// HTTP server for the expense tracker: JSON REST API + static frontend.
#include <cstdlib>
#include <iostream>
#include <string>

#include <httplib.h>
#include <nlohmann/json.hpp>

#include "expense_repository.hpp"
#include "validation.hpp"

using nlohmann::json;

namespace {

void send_json(httplib::Response& res, const json& body, int status = 200) {
    res.status = status;
    res.set_content(body.dump(), "application/json");
}

void send_error(httplib::Response& res, int status, const std::string& message) {
    send_json(res, {{"error", message}}, status);
}

std::string env_or(const char* name, const std::string& fallback) {
    const char* v = std::getenv(name);
    return v ? v : fallback;
}

// Reads the optional ?month=YYYY-MM parameter. Returns false (and writes a 400) if invalid.
bool read_month(const httplib::Request& req, httplib::Response& res, std::string& month) {
    month = req.get_param_value("month");
    if (!month.empty() && !is_valid_month(month)) {
        send_error(res, 400, "month must be YYYY-MM");
        return false;
    }
    return true;
}

}  // namespace

int main() {
    const auto db_path = env_or("DB_PATH", "expenses.db");
    const auto public_dir = env_or("PUBLIC_DIR", "public");
    const int port = std::stoi(env_or("PORT", "8080"));

    ExpenseRepository repo(db_path);
    httplib::Server server;
    server.set_mount_point("/", public_dir);

    server.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        send_json(res, {{"status", "ok"}});
    });

    server.Get("/api/categories", [](const httplib::Request&, httplib::Response& res) {
        send_json(res, categories());
    });

    server.Get("/api/expenses", [&](const httplib::Request& req, httplib::Response& res) {
        std::string month;
        if (!read_month(req, res, month)) return;
        send_json(res, repo.list(month, req.get_param_value("category")));
    });

    server.Post("/api/expenses", [&](const httplib::Request& req, httplib::Response& res) {
        try {
            send_json(res, repo.add(expense_from_json(json::parse(req.body))), 201);
        } catch (const json::parse_error&) {
            send_error(res, 400, "invalid JSON");
        } catch (const ValidationError& e) {
            send_error(res, 422, e.what());
        }
    });

    server.Get(R"(/api/expenses/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        if (auto e = repo.get(std::stoll(req.matches[1]))) return send_json(res, *e);
        send_error(res, 404, "expense not found");
    });

    server.Delete(R"(/api/expenses/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        if (repo.remove(std::stoll(req.matches[1]))) {
            res.status = 204;
            return;
        }
        send_error(res, 404, "expense not found");
    });

    server.Get("/api/summary", [&](const httplib::Request& req, httplib::Response& res) {
        std::string month;
        if (!read_month(req, res, month)) return;
        send_json(res, {{"month", month},
                        {"total_cents", repo.total(month)},
                        {"by_category", repo.summary_by_category(month)}});
    });

    // Unexpected errors (e.g. database failures) become a JSON 500 instead of crashing.
    server.set_exception_handler([](const httplib::Request&, httplib::Response& res, std::exception_ptr ep) {
        try {
            std::rethrow_exception(ep);
        } catch (const std::exception& e) {
            std::cerr << "error: " << e.what() << std::endl;
        }
        send_error(res, 500, "internal server error");
    });

    server.set_logger([](const httplib::Request& req, const httplib::Response& res) {
        std::cout << req.method << " " << req.path << " -> " << res.status << std::endl;
    });

    std::cout << "Listening on http://0.0.0.0:" << port << " (db: " << db_path << ")" << std::endl;
    if (!server.listen("0.0.0.0", port)) {
        std::cerr << "Failed to listen on port " << port << std::endl;
        return 1;
    }
    return 0;
}
