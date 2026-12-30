#pragma once

#include <functional>
#include <memory>

#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

#include "nexcart/application/categories/category_service.h"

namespace nexcart::http {

class CategoryController : public drogon::HttpController<CategoryController, false> {
public:
    explicit CategoryController(std::shared_ptr<application::categories::CategoryService> category_service);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(CategoryController::list_categories, "/api/v1/categories", drogon::Get);
    ADD_METHOD_TO(CategoryController::get_category, "/api/v1/categories/{id}", drogon::Get);
    METHOD_LIST_END

    void list_categories(const drogon::HttpRequestPtr& request,
                         std::function<void(const drogon::HttpResponsePtr&)>&& callback);
    void get_category(const drogon::HttpRequestPtr& request,
                      std::function<void(const drogon::HttpResponsePtr&)>&& callback);

private:
    std::shared_ptr<application::categories::CategoryService> category_service_;
};

}
