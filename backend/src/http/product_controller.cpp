#include "nexcart/http/product_controller.h"

#include <functional>
#include <memory>
#include <utility>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <json/json.h>

#include "nexcart/application/products/product_service.h"
#include "nexcart/http/api_response.h"
#include "nexcart/http/payload_helpers.h"
#include "nexcart/http/product_payload.h"

namespace nexcart::http {

ProductController::ProductController(std::shared_ptr<application::products::ProductService> product_service)
    : product_service_(std::move(product_service)) {}

void ProductController::list_products(const drogon::HttpRequestPtr& request,
                                      std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto query = parse_product_list_query(request, false);
    const auto result = product_service_->list_public_products(query);
    Json::Value data{Json::arrayValue};
    for (const auto& product : result.products) {
        data.append(product_to_json(product));
    }
    callback(success_response(data, pagination_meta(query.page, query.per_page, result.total_items)));
}

void ProductController::get_product(const drogon::HttpRequestPtr& request,
                                    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    const auto product_id = parse_path_id(request, "id");
    const auto product = product_service_->get_public_product(product_id);
    callback(success_response(product_to_json(product)));
}

}
