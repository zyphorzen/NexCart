#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/inventory/inventory_service.h"

namespace nexcart::http {

class AdminInventoryController : public drogon::HttpController<AdminInventoryController, false> {
public:
    explicit AdminInventoryController(std::shared_ptr<application::inventory::InventoryService> inventory_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AdminInventoryController::list_inventory, "/api/v1/admin/inventory", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminInventoryController::get_inventory, "/api/v1/admin/inventory/{id}", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminInventoryController::update_inventory, "/api/v1/admin/inventory/{id}", drogon::Patch,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminInventoryController::list_adjustments, "/api/v1/admin/inventory/{id}/adjustments", drogon::Get,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    ADD_METHOD_TO(AdminInventoryController::create_adjustment, "/api/v1/admin/inventory/{id}/adjustments", drogon::Post,
                  "nexcart::http::AuthMiddleware", "nexcart::http::AdminAuthorizationMiddleware");
    METHOD_LIST_END

    void list_inventory(const drogon::HttpRequestPtr& request,
                        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_inventory(const drogon::HttpRequestPtr& request,
                       std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void update_inventory(const drogon::HttpRequestPtr& request,
                          std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void list_adjustments(const drogon::HttpRequestPtr& request,
                          std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void create_adjustment(const drogon::HttpRequestPtr& request,
                           std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::inventory::InventoryService> inventory_service_;
};

}
