#include "nexcart/http/category_controller.h"

#include <functional>
#include <memory>
#include <utility>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/categories/category_service.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/category_payload.h"
#include "nexcart/http/payload_helpers.h"

namespace nexcart::http {

CategoryController::CategoryController(std::shared_ptr<application::categories::CategoryService> category_service)
    : category_service_(std::move(category_service)) {}

void CategoryController::list_categories(const drogon::HttpRequestPtr& request,
                                         std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto query = parse_category_list_query(request, false);
    const auto result = category_service_->list_public_categories(query);
    Json::Value data{Json::arrayValue};
    for (const auto& category : result.categories) {
        data.append(category_to_json(category));
    }
    callback(success_response(data, pagination_meta(query.page, query.per_page, result.total_items)));
}

void CategoryController::get_category(const drogon::HttpRequestPtr& request,
                                      std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto category_id = parse_path_id(request, "id");
    const auto category = category_service_->get_public_category(category_id);
    callback(success_response(category_to_json(category)));
}

}
