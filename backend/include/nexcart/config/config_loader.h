#pragma once

#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

#include "nexcart/config/app_config.h"

namespace nexcart::config {

struct ConfigError {
    std::string key;
    std::string message;
};

using EnvironmentReader = std::function<std::optional<std::string_view>(std::string_view)>;

[[nodiscard]] std::optional<std::string_view> read_process_environment(std::string_view name);
[[nodiscard]] std::expected<DatabaseConfig, ConfigError>
load_database_config(const EnvironmentReader& environment = read_process_environment);
[[nodiscard]] std::expected<AppConfig, ConfigError>
load_config(const EnvironmentReader& environment = read_process_environment);

}
