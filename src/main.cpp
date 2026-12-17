#include "seeder/csv_reader.hpp"

#include <libpq-fe.h>

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

struct ConnectionDeleter {
    void operator()(PGconn* connection) const noexcept {
        if (connection != nullptr) {
            PQfinish(connection);
        }
    }
};

struct ResultDeleter {
    void operator()(PGresult* result) const noexcept {
        if (result != nullptr) {
            PQclear(result);
        }
    }
};

using ConnectionPtr = std::unique_ptr<PGconn, ConnectionDeleter>;
using ResultPtr = std::unique_ptr<PGresult, ResultDeleter>;

ResultPtr execute_command(PGconn* connection, const char* sql, std::string_view operation) {
    ResultPtr result(PQexec(connection, sql));
    if (result == nullptr || PQresultStatus(result.get()) != PGRES_COMMAND_OK) {
        throw std::runtime_error(std::string(operation) + " failed: " + PQerrorMessage(connection));
    }
    return result;
}

bool insert_user(PGconn* connection, const portfolio::seeder::UserRecord& user) {
    constexpr const char* sql =
        "INSERT INTO portfolio_seed.users (email, display_name) "
        "VALUES ($1, $2) ON CONFLICT (email) DO NOTHING";
    const char* values[] = {user.email.c_str(), user.display_name.c_str()};

    ResultPtr result(PQexecParams(connection, sql, 2, nullptr, values, nullptr, nullptr, 0));
    if (result == nullptr || PQresultStatus(result.get()) != PGRES_COMMAND_OK) {
        throw std::runtime_error(std::string("insert failed: ") + PQerrorMessage(connection));
    }
    return std::string_view(PQcmdTuples(result.get())) == "1";
}

std::string connection_string_from_environment() {
#ifdef _WIN32
    char* value = nullptr;
    std::size_t length = 0;
    if (_dupenv_s(&value, &length, "DATA_SEEDER_CONNECTION") != 0 || value == nullptr) {
        return {};
    }
    std::unique_ptr<char, decltype(&std::free)> owned_value(value, &std::free);
    return std::string(owned_value.get());
#else
    const char* value = std::getenv("DATA_SEEDER_CONNECTION");
    return value == nullptr ? std::string{} : std::string(value);
#endif
}

}  // namespace

int main(int argc, char* argv[]) {
    const auto connection_string = connection_string_from_environment();
    if (connection_string.empty()) {
        std::cerr << "DATA_SEEDER_CONNECTION is required.\n";
        return 2;
    }

    const std::string csv_path = argc > 1 ? argv[1] : "data/users.csv";
    std::ifstream csv(csv_path);
    if (!csv) {
        std::cerr << "Unable to open the CSV input.\n";
        return 2;
    }

    try {
        const auto users = portfolio::seeder::read_users_csv(csv);
        ConnectionPtr connection(PQconnectdb(connection_string.c_str()));
        if (connection == nullptr || PQstatus(connection.get()) != CONNECTION_OK) {
            throw std::runtime_error(std::string("database connection failed: ") +
                                     (connection == nullptr ? "unknown error" : PQerrorMessage(connection.get())));
        }

        execute_command(connection.get(), "BEGIN", "begin transaction");
        try {
            execute_command(connection.get(),
                            "CREATE SCHEMA IF NOT EXISTS portfolio_seed",
                            "create schema");
            execute_command(connection.get(),
                            "CREATE TABLE IF NOT EXISTS portfolio_seed.users ("
                            "email TEXT PRIMARY KEY, display_name TEXT NOT NULL)",
                            "create table");

            std::size_t inserted = 0;
            for (const auto& user : users) {
                if (insert_user(connection.get(), user)) {
                    ++inserted;
                }
            }
            execute_command(connection.get(), "COMMIT", "commit transaction");
            std::cout << "inserted=" << inserted << " skipped=" << (users.size() - inserted) << '\n';
        } catch (...) {
            PQexec(connection.get(), "ROLLBACK");
            throw;
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}

