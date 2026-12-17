#include "seeder/csv_reader.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Function>
void require_throws(Function&& function, const std::string& message) {
    try {
        function();
    } catch (const std::exception&) {
        return;
    }
    throw std::runtime_error(message);
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        require(argc == 2, "expected the sample CSV path");
        std::ifstream sample(argv[1]);
        require(static_cast<bool>(sample), "unable to open the sample CSV");
        const auto users = portfolio::seeder::read_users_csv(sample);
        require(users.size() == 3, "sample CSV should contain three records");
        require(users[0].email == "ada@example.invalid", "unexpected first sample email");

        std::istringstream quoted(
            "email,display_name\n"
            "quoted@example.invalid,\"Example, Quoted\"\n");
        const auto quoted_users = portfolio::seeder::read_users_csv(quoted);
        require(quoted_users[0].display_name == "Example, Quoted", "quoted CSV field was not parsed");

        require_throws([] {
            std::istringstream input("email,display_name\nreal@sample.test,Reserved But Rejected\n");
            portfolio::seeder::read_users_csv(input);
        }, "an address outside the .invalid domain should be rejected");

        require_throws([] {
            std::istringstream input(
                "email,display_name\n"
                "duplicate@example.invalid,First\n"
                "duplicate@example.invalid,Second\n");
            portfolio::seeder::read_users_csv(input);
        }, "a duplicate address should be rejected");

        require_throws([] {
            std::istringstream input("name,email\nWrong Header,wrong@example.invalid\n");
            portfolio::seeder::read_users_csv(input);
        }, "an unexpected header should be rejected");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    std::cout << "csv_reader_tests passed\n";
    return 0;
}

