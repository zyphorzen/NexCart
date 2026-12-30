#pragma once

#include <functional>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

namespace nexcart::http {

class HealthController : public drogon::HttpController<HealthController, false> {
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(HealthController::check, "/api/v1/health", drogon::Get);
    METHOD_LIST_END

    void check(const drogon::HttpRequestPtr& request, std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};

}
