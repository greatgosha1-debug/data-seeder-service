#include "seeder/csv_reader.hpp"

#include <algorithm>
#include <cctype>
#include <set>
#include <stdexcept>
#include <utility>

namespace portfolio::seeder {
namespace {

std::string trim(std::string value) {
    const auto not_space = [](unsigned char ch) { return !std::isspace(ch); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), not_space).base(), value.end());
    return value;
}

std::vector<std::string> parse_csv_line(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;
    bool closed_quote = false;

    for (std::size_t index = 0; index < line.size(); ++index) {
        const char ch = line[index];
        if (quoted) {
            if (ch == '"') {
                if (index + 1 < line.size() && line[index + 1] == '"') {
                    field.push_back('"');
                    ++index;
                } else {
                    quoted = false;
                    closed_quote = true;
                }
            } else {
                field.push_back(ch);
            }
            continue;
        }

        if (closed_quote) {
            if (ch == ',') {
                fields.push_back(field);
                field.clear();
                closed_quote = false;
            } else if (!std::isspace(static_cast<unsigned char>(ch))) {
                throw std::runtime_error("unexpected character after a quoted CSV field");
            }
            continue;
        }

        if (ch == ',') {
            fields.push_back(trim(std::move(field)));
            field.clear();
        } else if (ch == '"') {
            if (!trim(field).empty()) {
                throw std::runtime_error("quote inside an unquoted CSV field");
            }
            field.clear();
            quoted = true;
        } else {
            field.push_back(ch);
        }
    }

    if (quoted) {
        throw std::runtime_error("unterminated quoted CSV field");
    }

    fields.push_back(closed_quote ? field : trim(std::move(field)));
    return fields;
}

}  // namespace

bool is_synthetic_email(std::string_view email) {
    if (email.find_first_of(" \t\r\n") != std::string_view::npos) {
        return false;
    }

    const auto at = email.find('@');
    if (at == std::string_view::npos || at == 0 || at != email.rfind('@')) {
        return false;
    }

    const auto domain = email.substr(at + 1);
    constexpr std::string_view reserved_suffix = ".invalid";
    return domain.size() > reserved_suffix.size() &&
           domain.compare(domain.size() - reserved_suffix.size(), reserved_suffix.size(), reserved_suffix) == 0;
}

std::vector<UserRecord> read_users_csv(std::istream& input) {
    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("CSV input is empty");
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    const auto header = parse_csv_line(line);
    if (header.size() != 2 || header[0] != "email" || header[1] != "display_name") {
        throw std::runtime_error("CSV header must be: email,display_name");
    }

    std::vector<UserRecord> users;
    std::set<std::string> seen_emails;
    std::size_t line_number = 1;

    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (trim(line).empty()) {
            continue;
        }

        const auto fields = parse_csv_line(line);
        if (fields.size() != 2 || fields[0].empty() || fields[1].empty()) {
            throw std::runtime_error("invalid CSV row at line " + std::to_string(line_number));
        }
        if (!is_synthetic_email(fields[0])) {
            throw std::runtime_error("non-synthetic email at line " + std::to_string(line_number));
        }
        if (!seen_emails.insert(fields[0]).second) {
            throw std::runtime_error("duplicate email at line " + std::to_string(line_number));
        }

        users.push_back(UserRecord{fields[0], fields[1]});
    }

    if (users.empty()) {
        throw std::runtime_error("CSV input contains no user records");
    }
    return users;
}

}  // namespace portfolio::seeder

