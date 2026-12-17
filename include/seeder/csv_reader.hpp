#pragma once

#include <istream>
#include <string>
#include <string_view>
#include <vector>

namespace portfolio::seeder {

struct UserRecord {
    std::string email;
    std::string display_name;
};

bool is_synthetic_email(std::string_view email);
std::vector<UserRecord> read_users_csv(std::istream& input);

}  // namespace portfolio::seeder

