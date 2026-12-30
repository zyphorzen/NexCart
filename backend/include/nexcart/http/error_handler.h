#pragma once

#include <exception>

#include <drogon/HttpAppFramework.h>
#include <drogon/HttpResponse.h>

namespace nexcart::http {

[[nodiscard]] drogon::HttpResponsePtr exception_response(const std::exception& error);
void register_error_handlers(drogon::HttpAppFramework& app);

}
