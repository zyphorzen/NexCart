#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "nexcart/application/authorization/authorization_service.h"
#include "nexcart/domain/users/address.h"
#include "nexcart/domain/users/address_repository.h"
#include "nexcart/domain/users/user.h"
#include "nexcart/domain/users/user_query.h"
#include "nexcart/domain/users/user_repository.h"

namespace nexcart::application::users {

struct UpdateProfileInput {
    std::optional<std::string> email;
    std::optional<std::string> full_name;
    std::optional<std::optional<std::string>> phone;
};

struct AdminUpdateUserInput {
    std::optional<std::string> email;
    std::optional<std::string> full_name;
    std::optional<std::optional<std::string>> phone;
    std::optional<std::string> role;
    std::optional<bool> is_active;
};

struct CreateAddressInput {
    std::string label{"Home"};
    std::string recipient_name;
    std::string phone;
    std::string address_line_1;
    std::optional<std::string> address_line_2;
    std::string city;
    std::optional<std::string> state;
    std::string postal_code;
    std::string country_code;
    bool is_default{false};
};

struct UpdateAddressInput {
    std::optional<std::string> label;
    std::optional<std::string> recipient_name;
    std::optional<std::string> phone;
    std::optional<std::string> address_line_1;
    std::optional<std::optional<std::string>> address_line_2;
    std::optional<std::string> city;
    std::optional<std::optional<std::string>> state;
    std::optional<std::string> postal_code;
    std::optional<std::string> country_code;
    std::optional<bool> is_default;
};

class UserService {
public:
    UserService(domain::users::UserRepository& users, domain::users::AddressRepository& addresses,
                const authorization::AuthorizationService& authorization);

    [[nodiscard]] domain::users::User get_profile(std::uint64_t actor_user_id, std::string_view actor_role);
    [[nodiscard]] domain::users::User update_profile(std::uint64_t actor_user_id, std::string_view actor_role,
                                                     const UpdateProfileInput& input);

    [[nodiscard]] std::vector<domain::users::Address> list_addresses(std::uint64_t actor_user_id,
                                                                     std::string_view actor_role);
    [[nodiscard]] domain::users::Address get_address(std::uint64_t actor_user_id, std::string_view actor_role,
                                                     std::uint64_t address_id);
    [[nodiscard]] domain::users::Address create_address(std::uint64_t actor_user_id, std::string_view actor_role,
                                                        const CreateAddressInput& input);
    [[nodiscard]] domain::users::Address update_address(std::uint64_t actor_user_id, std::string_view actor_role,
                                                        std::uint64_t address_id, const UpdateAddressInput& input);
    void delete_address(std::uint64_t actor_user_id, std::string_view actor_role, std::uint64_t address_id);

    [[nodiscard]] domain::users::UserListResult list_users(std::string_view actor_role,
                                                           const domain::users::UserListQuery& query);
    [[nodiscard]] domain::users::User get_user(std::string_view actor_role, std::uint64_t user_id);
    [[nodiscard]] domain::users::User update_user(std::uint64_t actor_user_id, std::string_view actor_role,
                                                  std::uint64_t user_id, const AdminUpdateUserInput& input);

private:
    [[nodiscard]] domain::users::User require_active_user(std::uint64_t user_id);
    [[nodiscard]] domain::users::Address require_owned_address(std::uint64_t actor_user_id, std::uint64_t address_id);

    domain::users::UserRepository& users_;
    domain::users::AddressRepository& addresses_;
    const authorization::AuthorizationService& authorization_;
};

}
