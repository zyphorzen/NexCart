#pragma once

#include <functional>

#include <drogon/orm/DbClient.h>

namespace nexcart::infrastructure::database {

using DbClientProvider = std::function<drogon::orm::DbClientPtr()>;

}
