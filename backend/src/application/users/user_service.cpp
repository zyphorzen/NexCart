#include "nexcart/application/users/user_service.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "nexcart/core/error.h"
#include "nexcart/core/validation.h"
#include "nexcart/domain/authorization/permission.h"
#include "nexcart/domain/authorization/role.h"

namespace nexcart::application::users {
namespace {

constexpr std::size_t maximum_full_name_length = 150;
constexpr std::size_t maximum_label_length = 50;
constexpr std::size_t maximum_recipient_name_length = 150;
constexpr std::size_t maximum_phone_length = 30;
constexpr std::size_t maximum_address_line_length = 255;
constexpr std::size_t maximum_city_length = 100;
constexpr std::size_t maximum_state_length = 100;
constexpr std::size_t maximum_postal_code_length = 20;
constexpr std::size_t maximum_search_length = 100;
constexpr std::size_t maximum_page = 1000000;
constexpr std::size_t maximum_per_page = 100;

void apply_email_field(const std::optional<std::string>& value, std::string& target,
                       std::vector<core::ErrorDetail>& details) {
    if (!value.has_value()) {
        return;
    }
    const std::string normalized = core::to_lower_ascii(core::trim(*value));
    if (!core::is_valid_email(normalized)) {
        details.push_back({"email", "must be a valid email address"});
        return;
    }
    target = normalized;
}

void apply_full_name_field(const std::optional<std::string>& value, std::string& target,
                           std::vector<core::ErrorDetail>& details) {
    if (!value.has_value()) {
        return;
    }
    const std::string normalized = core::trim(*value);
    if (normalized.empty() || normalized.size() > maximum_full_name_length) {
        details.push_back({"full_name", "must be between 1 and 150 characters"});
        return;
    }
    target = normalized;
}

void apply_phone_field(const std::optional<std::optional<std::string>>& value, std::optional<std::string>& target,
                       std::vector<core::ErrorDetail>& details) {
    if (!value.has_value()) {
        return;
    }
    if (!value->has_value()) {
        target = std::nullopt;
        return;
    }
    const std::string normalized = core::trim(**value);
    if (normalized.empty()) {
        target = std::nullopt;
        return;
    }
    if (!core::is_valid_phone(normalized)) {
        details.push_back({"phone", "must be a valid phone number with at most 30 characters"});
        return;
    }
    target = normalized;
}

void validate_address(domain::users::Address& address, std::vector<core::ErrorDetail>& details) {
    address.label = core::trim(address.label);
    if (address.label.empty() || address.label.size() > maximum_label_length) {
        details.push_back({"label", "must be between 1 and 50 characters"});
    }

    address.recipient_name = core::trim(address.recipient_name);
    if (address.recipient_name.empty() || address.recipient_name.size() > maximum_recipient_name_length) {
        details.push_back({"recipient_name", "must be between 1 and 150 characters"});
    }

    address.phone = core::trim(address.phone);
    if (!core::is_valid_phone(address.phone)) {
        details.push_back({"phone", "must be a valid phone number with at most 30 characters"});
    }

    address.address_line_1 = core::trim(address.address_line_1);
    if (address.address_line_1.empty() || address.address_line_1.size() > maximum_address_line_length) {
        details.push_back({"address_line_1", "must be between 1 and 255 characters"});
    }

    if (address.address_line_2.has_value()) {
        std::string line = core::trim(*address.address_line_2);
        if (line.empty()) {
            address.address_line_2 = std::nullopt;
        } else if (line.size() > maximum_address_line_length) {
            details.push_back({"address_line_2", "must be at most 255 characters"});
        } else {
            address.address_line_2 = std::move(line);
        }
    }

    address.city = core::trim(address.city);
    if (address.city.empty() || address.city.size() > maximum_city_length) {
        details.push_back({"city", "must be between 1 and 100 characters"});
    }

    if (address.state.has_value()) {
        std::string state = core::trim(*address.state);
        if (state.empty()) {
            address.state = std::nullopt;
        } else if (state.size() > maximum_state_length) {
            details.push_back({"state", "must be at most 100 characters"});
        } else {
            address.state = std::move(state);
        }
    }

    address.postal_code = core::trim(address.postal_code);
    if (address.postal_code.empty() || address.postal_code.size() > maximum_postal_code_length) {
        details.push_back({"postal_code", "must be between 1 and 20 characters"});
    }

    address.country_code = core::to_upper_ascii(core::trim(address.country_code));
    if (address.country_code.size() != 2U || !((address.country_code[0] >= 'A' && address.country_code[0] <= 'Z') &&
                                               (address.country_code[1] >= 'A' && address.country_code[1] <= 'Z'))) {
        details.push_back({"country_code", "must be a two-letter country code"});
    }
}

bool has_profile_change(const UpdateProfileInput& input) {
    return input.email.has_value() || input.full_name.has_value() || input.phone.has_value();
}

bool has_admin_user_change(const AdminUpdateUserInput& input) {
    return input.email.has_value() || input.full_name.has_value() || input.phone.has_value() ||
           input.role.has_value() || input.is_active.has_value();
}

bool has_address_change(const UpdateAddressInput& input) {
    return input.label.has_value() || input.recipient_name.has_value() || input.phone.has_value() ||
           input.address_line_1.has_value() || input.address_line_2.has_value() || input.city.has_value() ||
           input.state.has_value() || input.postal_code.has_value() || input.country_code.has_value() ||
           input.is_default.has_value();
}

void apply_address_changes(const UpdateAddressInput& input, domain::users::Address& address) {
    if (input.label.has_value()) {
        address.label = *input.label;
    }
    if (input.recipient_name.has_value()) {
        address.recipient_name = *input.recipient_name;
    }
    if (input.phone.has_value()) {
        address.phone = *input.phone;
    }
    if (input.address_line_1.has_value()) {
        address.address_line_1 = *input.address_line_1;
    }
    if (input.address_line_2.has_value()) {
        address.address_line_2 = *input.address_line_2;
    }
    if (input.city.has_value()) {
        address.city = *input.city;
    }
    if (input.state.has_value()) {
        address.state = *input.state;
    }
    if (input.postal_code.has_value()) {
        address.postal_code = *input.postal_code;
    }
    if (input.country_code.has_value()) {
        address.country_code = *input.country_code;
    }
    if (input.is_default.has_value()) {
        address.is_default = *input.is_default;
    }
}

}

UserService::UserService(domain::users::UserRepository& users, domain::users::AddressRepository& addresses,
                         const authorization::AuthorizationService& authorization)
    : users_(users), addresses_(addresses), authorization_(authorization) {}

domain::users::User UserService::get_profile(std::uint64_t actor_user_id, std::string_view actor_role) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_profile);
    return require_active_user(actor_user_id);
}

domain::users::User UserService::update_profile(std::uint64_t actor_user_id, std::string_view actor_role,
                                                const UpdateProfileInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_profile);
    domain::users::User user = require_active_user(actor_user_id);
    if (!has_profile_change(input)) {
        throw core::AppError(core::ErrorCode::validation_failed, "At least one profile field must be provided.");
    }

    std::vector<core::ErrorDetail> details;
    apply_email_field(input.email, user.email, details);
    apply_full_name_field(input.full_name, user.full_name, details);
    apply_phone_field(input.phone, user.phone, details);
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return users_.update(user);
}

std::vector<domain::users::Address> UserService::list_addresses(std::uint64_t actor_user_id,
                                                                std::string_view actor_role) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_addresses);
    [[maybe_unused]] const auto user = require_active_user(actor_user_id);
    return addresses_.list_by_user(actor_user_id);
}

domain::users::Address UserService::get_address(std::uint64_t actor_user_id, std::string_view actor_role,
                                                std::uint64_t address_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_addresses);
    [[maybe_unused]] const auto user = require_active_user(actor_user_id);
    return require_owned_address(actor_user_id, address_id);
}

domain::users::Address UserService::create_address(std::uint64_t actor_user_id, std::string_view actor_role,
                                                   const CreateAddressInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_addresses);
    [[maybe_unused]] const auto user = require_active_user(actor_user_id);

    domain::users::Address address;
    address.user_id = actor_user_id;
    address.label = input.label;
    address.recipient_name = input.recipient_name;
    address.phone = input.phone;
    address.address_line_1 = input.address_line_1;
    address.address_line_2 = input.address_line_2;
    address.city = input.city;
    address.state = input.state;
    address.postal_code = input.postal_code;
    address.country_code = input.country_code;
    address.is_default = input.is_default;

    std::vector<core::ErrorDetail> details;
    validate_address(address, details);
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return addresses_.create(address);
}

domain::users::Address UserService::update_address(std::uint64_t actor_user_id, std::string_view actor_role,
                                                   std::uint64_t address_id, const UpdateAddressInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_addresses);
    [[maybe_unused]] const auto user = require_active_user(actor_user_id);
    if (!has_address_change(input)) {
        throw core::AppError(core::ErrorCode::validation_failed, "At least one address field must be provided.");
    }

    domain::users::Address address = require_owned_address(actor_user_id, address_id);
    apply_address_changes(input, address);

    std::vector<core::ErrorDetail> details;
    validate_address(address, details);
    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return addresses_.update(address);
}

void UserService::delete_address(std::uint64_t actor_user_id, std::string_view actor_role, std::uint64_t address_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_own_addresses);
    [[maybe_unused]] const auto user = require_active_user(actor_user_id);
    if (!addresses_.remove(address_id, actor_user_id)) {
        throw core::AppError(core::ErrorCode::not_found, "Address not found.");
    }
}

domain::users::UserListResult UserService::list_users(std::string_view actor_role,
                                                      const domain::users::UserListQuery& query) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_users);

    std::vector<core::ErrorDetail> details;
    if (query.page < 1U || query.page > maximum_page) {
        details.push_back({"page", "must be between 1 and 1000000"});
    }
    if (query.per_page < 1U || query.per_page > maximum_per_page) {
        details.push_back({"per_page", "must be between 1 and 100"});
    }

    domain::users::UserListQuery normalized = query;
    if (query.search.has_value()) {
        const std::string search = core::trim(*query.search);
        if (search.size() > maximum_search_length) {
            details.push_back({"search", "must be at most 100 characters"});
        } else if (search.empty()) {
            normalized.search = std::nullopt;
        } else {
            normalized.search = search;
        }
    }
    if (query.role_name.has_value()) {
        const auto role = domain::authorization::parse_role(core::trim(*query.role_name));
        if (!role.has_value()) {
            details.push_back({"role", "must be either customer or admin"});
        } else {
            normalized.role_name = std::string{domain::authorization::to_string(*role)};
        }
    }

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return users_.list(normalized);
}

domain::users::User UserService::get_user(std::string_view actor_role, std::uint64_t user_id) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_users);
    const auto user = users_.find_by_id(user_id);
    if (!user.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "User not found.");
    }
    return *user;
}

domain::users::User UserService::update_user(std::uint64_t actor_user_id, std::string_view actor_role,
                                             std::uint64_t user_id, const AdminUpdateUserInput& input) {
    authorization_.require_permission(actor_role, domain::authorization::Permission::manage_users);
    const auto existing = users_.find_by_id(user_id);
    if (!existing.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "User not found.");
    }
    if (!has_admin_user_change(input)) {
        throw core::AppError(core::ErrorCode::validation_failed, "At least one user field must be provided.");
    }

    domain::users::User user = *existing;
    std::vector<core::ErrorDetail> details;
    if (input.role.has_value()) {
        const auto role = domain::authorization::parse_role(core::trim(*input.role));
        if (!role.has_value()) {
            details.push_back({"role", "must be either customer or admin"});
        } else if (user_id == actor_user_id && *role != domain::authorization::Role::admin) {
            details.push_back({"role", "you cannot change your own admin role"});
        } else {
            user.role_name = std::string{domain::authorization::to_string(*role)};
        }
    }
    if (input.is_active.has_value()) {
        if (user_id == actor_user_id && !*input.is_active) {
            details.push_back({"is_active", "you cannot deactivate your own account"});
        } else {
            user.is_active = *input.is_active;
        }
    }
    apply_email_field(input.email, user.email, details);
    apply_full_name_field(input.full_name, user.full_name, details);
    apply_phone_field(input.phone, user.phone, details);

    if (!details.empty()) {
        throw core::AppError(core::ErrorCode::validation_failed, std::move(details));
    }
    return users_.update(user);
}

domain::users::User UserService::require_active_user(std::uint64_t user_id) {
    const auto user = users_.find_by_id(user_id);
    if (!user.has_value() || !user->is_active) {
        throw core::AppError(core::ErrorCode::unauthorized);
    }
    return *user;
}

domain::users::Address UserService::require_owned_address(std::uint64_t actor_user_id, std::uint64_t address_id) {
    const auto address = addresses_.find_by_id_for_user(address_id, actor_user_id);
    if (!address.has_value()) {
        throw core::AppError(core::ErrorCode::not_found, "Address not found.");
    }
    return *address;
}

}
