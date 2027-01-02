# API Conventions

## Scope

This document defines the HTTP contract shared by every NexCart API endpoint. The conventions are implemented by the shared error model in `backend/include/nexcart/core/error.h`, the response builders in `backend/include/nexcart/http/api_response.h`, and the centralized handlers in `backend/include/nexcart/http/error_handler.h`.

## Transport and Versioning

- The API is RESTful and exchanges JSON.
- Versioned routes live under `/api/v1`. Breaking changes require a new version prefix; additive changes may be introduced within an existing version.
- Requests with a body send `Content-Type: application/json`. Clients should send `Accept: application/json`.
- JSON responses use `application/json` and UTF-8 encoding. Drogon emits `application/json; charset=utf-8`.
- JSON property names use `snake_case`.
- Collection resources use plural nouns. State transitions that cannot be represented cleanly with standard HTTP methods use explicit action sub-resources.

## Success Responses

Every JSON success response uses the same envelope:

```json
{
  "success": true,
  "data": {}
}
```

- `success` is always `true`.
- `data` contains the resource, collection, or operation result.
- `meta` is optional and appears only when supplementary information is needed, such as pagination metadata for collections.

Single resource example:

```json
{
  "success": true,
  "data": {
    "id": 42,
    "name": "Example product"
  }
}
```

Collection example with pagination metadata:

```json
{
  "success": true,
  "data": [],
  "meta": {
    "pagination": {
      "page": 1,
      "per_page": 20,
      "total_items": 0,
      "total_pages": 0
    }
  }
}
```

Status code usage:

- `200 OK` for successful reads, updates, and actions that return a body.
- `201 Created` for resource creation. The created resource is returned in `data`.
- `204 No Content` for successful operations with no response body, such as deletion or logout. Responses with status `204` have an empty body and no JSON envelope.

## Error Responses

Every error response uses the same envelope:

```json
{
  "success": false,
  "error": {
    "code": "validation_failed",
    "message": "The request contains invalid data.",
    "details": [
      {
        "field": "email",
        "message": "must be a valid email address"
      }
    ]
  }
}
```

- `success` is always `false`.
- `error.code` is a stable, machine-readable identifier. Clients branch on this value rather than on the human-readable message.
- `error.message` is a safe, human-readable description of the failure.
- `error.details` is optional and is omitted when no field-level information exists. When present, each item contains a `field` and a `message`.
- Error responses never contain stack traces, SQL statements, internal identifiers, secrets, or unexpected exception messages.

### Error Codes

| Error Code           | HTTP Status | Default Message                                               | Typical Use                                                   |
| -------------------- | ----------- | ------------------------------------------------------------- | ------------------------------------------------------------- |
| `bad_request`        | 400         | The request could not be understood.                          | Malformed syntax, invalid query parameters, invalid JSON      |
| `validation_failed`  | 422         | The request contains invalid data.                            | Well-formed requests failing field or business validation    |
| `unauthorized`       | 401         | Authentication is required.                                   | Missing, invalid, or expired authentication credentials       |
| `forbidden`          | 403         | You do not have permission to perform this action.            | Authenticated users lacking required permissions              |
| `not_found`          | 404         | The requested resource was not found.                         | Unknown routes or missing resources                           |
| `method_not_allowed` | 405         | The request method is not allowed for this resource.          | Unsupported HTTP method for an existing route                 |
| `conflict`           | 409         | The request conflicts with the current state of the resource. | Duplicate unique values, invalid state transitions            |
| `rate_limited`       | 429         | Too many requests. Please try again later.                    | Rate limits or abuse protection                               |
| `internal_error`     | 500         | An unexpected error occurred.                                 | Unexpected exceptions and internal failures                   |
| `service_unavailable` | 503        | The service is temporarily unavailable.                       | Dependency outages and temporary unavailability               |

### Error Handling Rules

- Application and domain code signals expected failures by throwing `nexcart::core::AppError` with an `ErrorCode`, an optional message, and optional field details.
- The HTTP layer maps `ErrorCode` values to HTTP statuses and builds the error envelope. Controllers do not construct error envelopes manually.
- Exceptions escaping request handlers are handled centrally. `AppError` values are translated to their mapped status and envelope. Any other exception is logged and returned as `500` with the default `internal_error` message and no internal details.
- Framework-generated errors are returned through the same envelope. Unmatched routes return `404` with `not_found`; unsupported methods return `405` with `method_not_allowed`; unknown framework statuses map to `bad_request` for client errors and `internal_error` for server errors.
- Unexpected error details are logged server-side only. Responses never expose exception messages for `internal_error`.

## Request Validation

- Validate request bodies, path parameters, query parameters, and headers at the HTTP boundary before invoking application services.
- Malformed request syntax returns `400` with `bad_request`.
- Structurally valid requests that fail field or domain validation return `422` with `validation_failed` and field-level `details` where applicable.
- Application and domain layers enforce invariants independently of transport validation.

## Health Check

`GET /api/v1/health` verifies database connectivity by executing a lightweight query against MySQL.

Successful response (`200 OK`):

```json
{
  "success": true,
  "data": {
    "status": "ok",
    "database": "up"
  }
}
```

When the database check fails or times out, the endpoint returns `503` with the standard error envelope and the `service_unavailable` code. The database client error is logged server-side and is not exposed to the caller.

## Authentication and Authorization Responses

- Protected endpoints require `Authorization: Bearer <access_token>`.
- Missing, malformed, invalid, or expired credentials return `401` with `unauthorized`.
- Authenticated requests without sufficient permission return `403` with `forbidden`.
- Roles and permissions are defined centrally and enforced by route middleware and application services. Each account has exactly one role: `customer` or `admin`.

| Role       | Permissions                                                                                                                                                |
| ---------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `customer` | `access_customer_area`, `manage_own_profile`, `manage_own_addresses`, `manage_own_cart`, `place_orders`, `view_own_orders`                                |
| `admin`    | `access_admin_area`, `manage_users`, `manage_categories`, `manage_products`, `manage_inventory`, `manage_orders`, `manage_payments`, `view_analytics`      |

### Protected Authorization Endpoints

| Method | Path                       | Authentication | Success       | Purpose                                              |
| ------ | -------------------------- | -------------- | ------------- | ---------------------------------------------------- |
| `GET`  | `/api/v1/admin/access`     | Admin bearer   | `200 OK`      | Verify administrative access and list permissions    |
| `GET`  | `/api/v1/customer/access`  | Customer bearer| `200 OK`      | Verify customer access and list permissions          |

Successful responses return the effective role and its permission names:

```json
{
  "success": true,
  "data": {
    "role": "admin",
    "permissions": [
      "access_admin_area",
      "manage_users",
      "manage_categories",
      "manage_products",
      "manage_inventory",
      "manage_orders",
      "manage_payments",
      "view_analytics"
    ]
  }
}
```

A missing or invalid token returns `401` with `unauthorized`, while a valid token for the other role returns `403` with `forbidden`. New protected resources add their required permissions to the central policy rather than duplicating role checks in controllers.

### Authentication Endpoints

| Method | Path                    | Authentication | Success            | Purpose                                      |
| ------ | ----------------------- | -------------- | ------------------ | -------------------------------------------- |
| `POST` | `/api/v1/auth/register` | Public         | `201 Created`      | Create a customer account and start a session |
| `POST` | `/api/v1/auth/login`    | Public         | `200 OK`           | Authenticate with email and password          |
| `POST` | `/api/v1/auth/refresh`  | Public         | `200 OK`           | Rotate a refresh token and issue a new session |
| `POST` | `/api/v1/auth/logout`   | Bearer token   | `204 No Content`   | Revoke a refresh token for the current user   |
| `GET`  | `/api/v1/auth/me`       | Bearer token   | `200 OK`           | Return the authenticated user                 |

Registration accepts `email`, `password`, and `full_name`, with an optional `phone`. Registration and login return the user alongside `token_type`, `access_token`, `refresh_token`, and `expires_in` in `data`. Refresh accepts `refresh_token` and returns the new token fields in `data`. Refresh tokens are single-use: rotating a token revokes the previous token, and reusing or presenting an expired token returns `401` with `unauthorized`.

User objects contain `id`, `email`, `full_name`, `phone`, `role`, `is_active`, `email_verified_at`, `created_at`, and `updated_at`, and never include password hashes. Duplicate registration returns `409` with `conflict`. Failed login for unknown, inactive, or mismatched accounts returns `401` with `unauthorized` and the message `Invalid email or password.`. Invalid request fields return `422` with `validation_failed` and field-level details, while malformed JSON returns `400` with `bad_request`. Logout requires a bearer access token and a `refresh_token` in the request body; it revokes only a token owned by the authenticated user and responds with an empty `204` body.

### User Management Endpoints

Customer profile and address endpoints require a customer bearer token with `manage_own_profile` or `manage_own_addresses` permissions:

| Method   | Path                                  | Authentication  | Success      | Purpose                              |
| -------- | ------------------------------------- | --------------- | ------------ | ------------------------------------ |
| `GET`    | `/api/v1/users/me`                    | Customer bearer | `200 OK`     | Return the authenticated profile     |
| `PATCH`  | `/api/v1/users/me`                    | Customer bearer | `200 OK`     | Update the authenticated profile     |
| `GET`    | `/api/v1/users/me/addresses`          | Customer bearer | `200 OK`     | List owned addresses                 |
| `POST`   | `/api/v1/users/me/addresses`          | Customer bearer | `201 Created`| Create an owned address              |
| `GET`    | `/api/v1/users/me/addresses/{id}`     | Customer bearer | `200 OK`     | Return an owned address              |
| `PATCH`  | `/api/v1/users/me/addresses/{id}`     | Customer bearer | `200 OK`     | Update an owned address              |
| `DELETE` | `/api/v1/users/me/addresses/{id}`     | Customer bearer | `204 No Content` | Delete an owned address          |

Profile updates accept any non-empty subset of `email`, `full_name`, and `phone`. `phone` accepts a string or `null`; `null` or whitespace-only text clears the value. Email addresses are trimmed and lowercased, duplicate emails return `409` with `conflict`, and invalid fields return `422` with `validation_failed`. Profile responses use the same user object shape as authentication endpoints and never include password hashes.

Address objects contain `id`, `label`, `recipient_name`, `phone`, `address_line_1`, `address_line_2`, `city`, `state`, `postal_code`, `country_code`, `is_default`, `created_at`, and `updated_at`. Creating or replacing an address validates all required fields, normalizes whitespace, and uppercases the two-letter `country_code`. `label` defaults to `Home` when omitted during creation. `address_line_2` and `state` are nullable; sending `null` or whitespace-only text clears them. Address updates accept any non-empty subset of address fields. The first address created for a customer becomes the default automatically. Setting `is_default` to `true` clears any previous default, deleting or unsetting the default promotes another owned address so one default remains whenever the customer has addresses. Missing addresses and addresses owned by another user return `404` with `not_found`. Invalid path IDs return `422` with `validation_failed` and the `id` field.

Administrative user management endpoints require an admin bearer token with `manage_users` permission:

| Method  | Path                       | Authentication | Success   | Purpose                                     |
| ------- | -------------------------- | -------------- | --------- | ------------------------------------------- |
| `GET`   | `/api/v1/admin/users`      | Admin bearer   | `200 OK`  | List users with pagination and filters      |
| `GET`   | `/api/v1/admin/users/{id}` | Admin bearer   | `200 OK`  | Return a user                               |
| `PATCH` | `/api/v1/admin/users/{id}` | Admin bearer   | `200 OK`  | Update a user's role, status, or profile    |

`GET /api/v1/admin/users` returns user objects in `data` and pagination metadata in `meta.pagination` with `page`, `per_page`, `total_items`, and `total_pages`. Supported query parameters are `page` (`1` to `1000000`, default `1`), `per_page` (`1` to `100`, default `20`), `search` (case-insensitive email or full-name match, at most `100` characters), `role` (`customer` or `admin`), `is_active` (`true`, `false`, `1`, or `0`), `sort_by` (`created_at`, `updated_at`, `email`, or `full_name`, default `created_at`), and `sort_order` (`asc` or `desc`, default `desc`). Invalid query parameters return `422` with `validation_failed` and field-level details.

`PATCH /api/v1/admin/users/{id}` accepts any non-empty subset of `email`, `full_name`, `phone`, `role`, and `is_active`. Administrators cannot change their own admin role or deactivate their own account, which returns `422` with `validation_failed`. Unknown users return `404` with `not_found`, duplicate emails return `409` with `conflict`, and responses return the updated user object.

### Category Endpoints

Public category browsing requires no authentication:

| Method | Path                      | Authentication | Success  | Purpose                                    |
| ------ | ------------------------- | -------------- | -------- | ------------------------------------------ |
| `GET`  | `/api/v1/categories`      | Public         | `200 OK` | List active categories with pagination     |
| `GET`  | `/api/v1/categories/{id}` | Public         | `200 OK` | Return an active category                  |

Category objects contain `id`, `parent_id`, `name`, `slug`, `description`, `is_active`, `created_at`, and `updated_at`. `parent_id` and `description` are nullable. Public listings and lookups expose only active categories, and inactive or missing categories return `404` with `not_found`.

Administrative category endpoints require an admin bearer token with `manage_categories` permission:

| Method   | Path                            | Authentication | Success          | Purpose                                      |
| -------- | ------------------------------- | -------------- | ---------------- | -------------------------------------------- |
| `GET`    | `/api/v1/admin/categories`      | Admin bearer   | `200 OK`         | List categories with pagination and filters  |
| `POST`   | `/api/v1/admin/categories`      | Admin bearer   | `201 Created`    | Create a category                            |
| `GET`    | `/api/v1/admin/categories/{id}` | Admin bearer   | `200 OK`         | Return a category                            |
| `PATCH`  | `/api/v1/admin/categories/{id}` | Admin bearer   | `200 OK`         | Update a category                            |
| `DELETE` | `/api/v1/admin/categories/{id}` | Admin bearer   | `204 No Content` | Delete a category                            |

Both category listings return category objects in `data` and pagination metadata in `meta.pagination` with `page`, `per_page`, `total_items`, and `total_pages`. Supported query parameters are `page` (`1` to `1000000`, default `1`), `per_page` (`1` to `100`, default `20`), `search` (case-insensitive name or slug match, at most `100` characters), `parent_id` (positive integer), `sort_by` (`name`, `created_at`, or `updated_at`, default `name`), and `sort_order` (`asc` or `desc`, default `asc`). The administrative listing additionally supports `is_active` (`true`, `false`, `1`, or `0`). Invalid query parameters return `422` with `validation_failed` and field-level details.

Creating a category requires `name` and accepts optional `slug`, `description`, `parent_id`, and `is_active`. Names are trimmed and limited to `100` characters. Slugs are trimmed, lowercased, limited to `120` characters, and normalized so spaces, underscores, and repeated hyphens become single hyphens; only letters, numbers, spaces, underscores, and hyphens are accepted. When `slug` is omitted, it is generated from the name. Descriptions are trimmed, cleared by `null` or whitespace-only text, and limited to `500` characters. `is_active` defaults to `true`, and `parent_id` must reference an existing category.

Category updates accept any non-empty subset of `name`, `slug`, `description`, `parent_id`, and `is_active`. `description` and `parent_id` accept `null` or whitespace-only text to clear the value, while `slug` cannot be cleared. Parents cannot reference the category itself or create a hierarchy cycle, which returns `422` with `validation_failed` and the `parent_id` field. Duplicate names or slugs return `409` with `conflict`. Deleting a category that has children or is still in use returns `409` with `conflict`. Unknown categories return `404` with `not_found`, and invalid path IDs return `422` with `validation_failed` and the `id` field.

### Product Endpoints

Public product catalog browsing requires no authentication:

| Method | Path                    | Authentication | Success  | Purpose                                  |
| ------ | ----------------------- | -------------- | -------- | ---------------------------------------- |
| `GET`  | `/api/v1/products`      | Public         | `200 OK` | List active products with pagination     |
| `GET`  | `/api/v1/products/{id}` | Public         | `200 OK` | Return an active product with its images |

Product objects contain `id`, `category_id`, `name`, `slug`, `sku`, `description`, `price`, `is_active`, `images`, `created_at`, and `updated_at`. `description` is nullable, and `price` is exchanged as a decimal string with two fractional digits. Image objects contain `id`, `url`, `alt_text`, `sort_order`, `created_at`, and `updated_at`; `alt_text` is nullable and images are ordered by `sort_order` then `id`. Public listings and lookups expose only active products, and inactive or missing products return `404` with `not_found`.

Administrative product endpoints require an admin bearer token with `manage_products` permission:

| Method   | Path                          | Authentication | Success          | Purpose                                      |
| -------- | ----------------------------- | -------------- | ---------------- | -------------------------------------------- |
| `GET`    | `/api/v1/admin/products`      | Admin bearer   | `200 OK`         | List products with pagination and filters    |
| `POST`   | `/api/v1/admin/products`      | Admin bearer   | `201 Created`    | Create a product with optional images        |
| `GET`    | `/api/v1/admin/products/{id}` | Admin bearer   | `200 OK`         | Return a product                             |
| `PATCH`  | `/api/v1/admin/products/{id}` | Admin bearer   | `200 OK`         | Update a product and optionally its images   |
| `DELETE` | `/api/v1/admin/products/{id}` | Admin bearer   | `204 No Content` | Delete a product                             |

Both product listings return product objects in `data` and pagination metadata in `meta.pagination` with `page`, `per_page`, `total_items`, and `total_pages`. Supported query parameters are `page` (`1` to `1000000`, default `1`), `per_page` (`1` to `100`, default `20`), `search` (case-insensitive name, slug, SKU, or description match, at most `100` characters), `category_id` (positive integer), `min_price`, `max_price` (decimal amounts with at most two fractional digits), `sort_by` (`name`, `price`, `created_at`, or `updated_at`, default `created_at`), and `sort_order` (`asc` or `desc`, default `desc`). The administrative listing additionally supports `is_active` (`true`, `false`, `1`, or `0`). `max_price` must be greater than or equal to `min_price`, and invalid query parameters return `422` with `validation_failed` and field-level details.

Creating a product requires `category_id`, `name`, `sku`, and `price`, and accepts optional `slug`, `description`, `is_active`, and `images`. Names are trimmed and limited to `150` characters. Slugs follow category slug normalization, are limited to `180` characters, and are generated from the name when omitted. SKUs are trimmed, uppercased, limited to `64` characters, and accept letters, numbers, hyphens, underscores, and periods. Descriptions are trimmed, cleared by `null` or whitespace-only text, and limited to `5000` characters. `price` accepts a decimal string or JSON number from `0` to `9999999999.99` with at most two fractional digits and is returned as a two-decimal string. `is_active` defaults to `true`, and `category_id` must reference an existing category. `images` accepts up to `20` objects with a required `url` (up to `500` characters without whitespace), optional `alt_text` (up to `255` characters), and optional `sort_order` (`0` to `10000`, defaulting to array position).

Product updates accept any non-empty subset of `category_id`, `name`, `slug`, `sku`, `description`, `price`, `is_active`, and `images`. `description` accepts `null` or whitespace-only text to clear the value, `slug` cannot be cleared, and sending `images` replaces the complete ordered image list (an empty array removes all images). Duplicate slugs or SKUs return `409` with `conflict`. Deleting a product that is still in use returns `409` with `conflict`. Unknown products return `404` with `not_found`, invalid path IDs return `422` with `validation_failed` and the `id` field, and invalid fields return field-level details under `validation_failed`.

### Inventory Endpoints

Administrative inventory endpoints require an admin bearer token with `manage_inventory` permission:

| Method | Path                                                | Authentication | Success       | Purpose                                          |
| ------ | --------------------------------------------------- | -------------- | ------------- | ------------------------------------------------ |
| `GET`  | `/api/v1/admin/inventory`                           | Admin bearer   | `200 OK`      | List inventory items with pagination and filters |
| `GET`  | `/api/v1/admin/inventory/{id}`                      | Admin bearer   | `200 OK`      | Return inventory for a product                   |
| `PATCH`| `/api/v1/admin/inventory/{id}`                      | Admin bearer   | `200 OK`      | Update a product's low-stock threshold           |
| `GET`  | `/api/v1/admin/inventory/{id}/adjustments`          | Admin bearer   | `200 OK`      | List stock adjustment history                    |
| `POST` | `/api/v1/admin/inventory/{id}/adjustments`          | Admin bearer   | `201 Created` | Apply a stock adjustment                         |

Inventory objects contain `id`, `product_id`, `quantity_on_hand`, `quantity_reserved`, `quantity_available`, `low_stock_threshold`, `is_low_stock`, `created_at`, and `updated_at`. `quantity_available` is `quantity_on_hand - quantity_reserved`, and `is_low_stock` is true when `quantity_available` is less than or equal to `low_stock_threshold`. New products start with a zero-quantity inventory record, existing products are seeded by migration, and retrieving a product's inventory ensures its record exists. In inventory paths, `{id}` identifies the product. Unknown products return `404` with `not_found`, and invalid path IDs return `422` with `validation_failed` and the `id` field.

The inventory listing returns inventory objects in `data` and pagination metadata in `meta.pagination` with `page`, `per_page`, `total_items`, and `total_pages`. Supported query parameters are `page` (`1` to `1000000`, default `1`), `per_page` (`1` to `100`, default `20`), `product_id` (positive integer), `low_stock` (`true`, `false`, `1`, or `0`), `sort_by` (`product_id`, `quantity_on_hand`, `quantity_available`, or `updated_at`, default `updated_at`), and `sort_order` (`asc` or `desc`, default `desc`). Invalid query parameters return `422` with `validation_failed` and field-level details.

Updating inventory accepts `low_stock_threshold` as an integer from `0` to `1000000000` and returns the updated inventory object; a request without the field returns `422` with `validation_failed`.

Stock adjustments accept a required `delta` integer between `-1000000000` and `1000000000` excluding `0`, and an optional `reason` string that is trimmed, clears to `null` when missing, `null`, or whitespace-only, and is limited to `255` characters. Adjustments apply inside a row-locked transaction, return `201 Created` with the adjustment object, and reject reductions that would put on-hand stock below reserved stock with `409` and `conflict`. Results exceeding `1000000000` on-hand units return `422` with `validation_failed`. Adjustment objects contain `id`, `product_id`, `delta`, `quantity_before`, `quantity_after`, `reason`, and `created_at`. Adjustment history returns adjustment objects in `data` ordered newest first and pagination metadata in `meta.pagination` with `page` and `per_page` validation matching the inventory listing.

Stock reservations used by purchasing flows execute inside row-locked transactions: reserving decrements available quantity, releasing restores it, and completing a reservation reduces both on-hand and reserved quantities. Insufficient available or reserved stock returns `409` with `conflict`, and requested quantities must be between `1` and `1000000000`.

### Cart Endpoints

Cart endpoints require a customer bearer token with `manage_own_cart` permission and always operate on the authenticated customer's own cart:

| Method   | Path                          | Authentication  | Success          | Purpose                                      |
| -------- | ----------------------------- | --------------- | ---------------- | -------------------------------------------- |
| `GET`    | `/api/v1/cart`                | Customer bearer | `200 OK`         | Return the authenticated customer's cart     |
| `POST`   | `/api/v1/cart/items`          | Customer bearer | `201 Created` / `200 OK` | Add a product or increment its quantity |
| `PATCH`  | `/api/v1/cart/items/{id}`     | Customer bearer | `200 OK`         | Update a cart item's quantity                |
| `DELETE` | `/api/v1/cart/items/{id}`     | Customer bearer | `204 No Content` | Remove a product from the cart               |

Cart objects contain `id`, `user_id`, `items`, `total_quantity`, `subtotal`, `created_at`, and `updated_at`. Each item contains `id`, `product_id`, `name`, `slug`, `sku`, `price`, `quantity`, `line_total`, `available_quantity`, `is_available`, `created_at`, and `updated_at`. A cart is created automatically on the first request for a customer, and `items` are ordered by item ID. `subtotal` is the sum of line totals, and each `line_total` is the current product price multiplied by quantity, both formatted as two-decimal strings. `is_available` is true when the product is active and its available inventory covers the item quantity; unavailable items remain in the cart with the current `available_quantity`, while items whose products no longer exist are omitted.

Adding an item requires `product_id` as a positive integer and accepts an optional `quantity` integer from `1` to `1000000`, defaulting to `1`. Adding a product already in the cart increments its quantity. The response returns `201 Created` when a new item row is created and `200 OK` when an existing item is incremented, with the updated cart object in `data`. Products must exist and be active, otherwise `404` with `not_found` is returned. Quantities exceeding the product's available stock return `409` with `conflict`, and combined quantities above `1000000` return `422` with `validation_failed` and the `quantity` field.

Updating an item requires `quantity` from `1` to `1000000` and returns the updated cart object. Removing an item returns an empty `204` body. Item updates and removals only affect items owned by the authenticated customer, so missing items or items belonging to another cart return `404` with `not_found`. Updating an item whose product is inactive returns `404` with `not_found`, and exceeding available stock returns `409` with `conflict`. Invalid path IDs return `422` with `validation_failed` and the `id` field, while invalid fields return field-level details under `validation_failed`.

### Order Endpoints

Customer order endpoints require a customer bearer token: placing and cancelling orders requires `place_orders`, while listing and viewing orders requires `view_own_orders`:

| Method | Path                         | Authentication  | Success       | Purpose                                     |
| ------ | ---------------------------- | --------------- | ------------- | ------------------------------------------- |
| `POST` | `/api/v1/orders`             | Customer bearer | `201 Created` | Check out the authenticated customer's cart |
| `GET`  | `/api/v1/orders`             | Customer bearer | `200 OK`      | List the authenticated customer's orders    |
| `GET`  | `/api/v1/orders/{id}`        | Customer bearer | `200 OK`      | Return an owned order                       |
| `POST` | `/api/v1/orders/{id}/cancel` | Customer bearer | `200 OK`      | Cancel an owned pending order               |

Order objects contain `id`, `user_id`, `status`, `subtotal`, `total_amount`, `shipping_address`, `items`, `cancelled_at`, `created_at`, and `updated_at`. `shipping_address` contains `recipient_name`, `phone`, `address_line_1`, `address_line_2`, `city`, `state`, `postal_code`, and `country_code`, with `address_line_2` and `state` nullable. Order items contain `id`, `product_id`, `product_name`, `product_slug`, `product_sku`, `unit_price`, `quantity`, `line_total`, `created_at`, and `updated_at`. Monetary values are two-decimal strings, and order items preserve the product name, slug, SKU, and unit price at checkout time. `cancelled_at` is `null` unless the order is cancelled. Order statuses are `pending`, `confirmed`, `processing`, `shipped`, `delivered`, and `cancelled`; new orders start as `pending`.

Creating an order requires `address_id` as a positive integer referencing an address owned by the authenticated customer, otherwise `404` with `not_found` is returned. Checkout requires a non-empty cart, active products, and sufficient available stock; unavailable products or insufficient stock return `409` with `conflict`. Checkout atomically creates the order and item snapshots, reserves stock for every item, and clears the cart inside one transaction. Snapshot prices, line totals, subtotal, and `total_amount` use two-decimal strings and reflect catalog prices at checkout time. Empty carts return `422` with `validation_failed` and the `cart` field, and invalid `address_id` values return the `address_id` field.

Customer order listings return order objects in `data` with pagination metadata in `meta.pagination`. Supported query parameters are `page` (`1` to `1000000`, default `1`), `per_page` (`1` to `100`, default `20`), `status` (one of the six order statuses), `sort_by` (`created_at`, `updated_at`, or `total_amount`, default `created_at`), and `sort_order` (`asc` or `desc`, default `desc`). Listings and detail lookups only expose orders owned by the authenticated customer, so other orders return `404` with `not_found`. Invalid path IDs return `422` with `validation_failed` and the `id` field, and invalid query parameters return field-level details.

Customers may cancel only their own `pending` orders through `POST /api/v1/orders/{id}/cancel`, which releases reserved stock and sets `cancelled_at`. Orders in other statuses return `409` with `conflict`.

Administrative order endpoints require an admin bearer token with `manage_orders` permission:

| Method  | Path                                  | Authentication | Success  | Purpose                                      |
| ------- | ------------------------------------- | -------------- | -------- | -------------------------------------------- |
| `GET`   | `/api/v1/admin/orders`                | Admin bearer   | `200 OK` | List all orders with pagination and filters  |
| `GET`   | `/api/v1/admin/orders/{id}`           | Admin bearer   | `200 OK` | Return any order                             |
| `PATCH` | `/api/v1/admin/orders/{id}/status`    | Admin bearer   | `200 OK` | Update an order's status                     |

The administrative listing supports the same pagination, status, sorting, and ordering parameters as the customer listing plus `user_id` as a positive integer filter. It returns all matching order objects in `data` with pagination metadata in `meta.pagination`.

`PATCH /api/v1/admin/orders/{id}/status` requires a `status` string and returns the updated order object. Allowed transitions are `pending` to `confirmed` or `cancelled`, `confirmed` to `processing` or `cancelled`, `processing` to `shipped` or `cancelled`, and `shipped` to `delivered`. Moving to `cancelled` releases reserved stock and sets `cancelled_at`. Invalid status values return `422` with `validation_failed` and the `status` field, while invalid transitions or transitions from `delivered` and `cancelled` return `409` with `conflict`.

### Payment Endpoints

Customer payment endpoints require a customer bearer token. Creating, verifying, and cancelling payments requires `place_orders`, while listing and viewing payments requires `view_own_orders`:

| Method | Path                              | Authentication  | Success           | Purpose                                              |
| ------ | --------------------------------- | --------------- | ----------------- | ---------------------------------------------------- |
| `POST` | `/api/v1/payments`                | Customer bearer | `201 Created` / `200 OK` | Initiate a payment for an owned pending order |
| `GET`  | `/api/v1/payments`                | Customer bearer | `200 OK`          | List the authenticated customer's payments           |
| `GET`  | `/api/v1/payments/{id}`           | Customer bearer | `200 OK`          | Return an owned payment                              |
| `POST` | `/api/v1/payments/{id}/verify`    | Customer bearer | `200 OK`          | Verify an owned pending payment with the provider    |
| `POST` | `/api/v1/payments/{id}/cancel`    | Customer bearer | `200 OK`          | Cancel an owned pending payment                      |

Payment objects contain `id`, `order_id`, `user_id`, `provider`, `provider_reference`, `idempotency_key`, `status`, `amount`, `currency`, `failure_reason`, `paid_at`, `created_at`, and `updated_at`. `failure_reason` and `paid_at` are nullable. Payment statuses are `pending`, `paid`, `failed`, `cancelled`, and `refunded`; new payments start as `pending`. `amount` is a two-decimal string copied from the order total at initiation, and `currency` is a three-letter uppercase code defaulting to `USD`. `paid_at` is set when verification succeeds, while `failure_reason` explains a failed verification.

Creating a payment requires `order_id` as a positive integer referencing an order owned by the authenticated customer and `idempotency_key` as a string of `1` to `100` characters using letters, numbers, hyphens, underscores, periods, or colons. The optional `provider` string defaults to `mock` and must name a supported provider. Payment creation is idempotent per customer: repeating the same `idempotency_key` for the same order returns the existing payment with `200 OK` and does not create another record, while reusing a key for a different order returns `409` with `conflict`. Only one payment in `pending` or `paid` status may exist per order, so an order with an active payment rejects new keys with `409` and `conflict`. Unknown or non-pending orders return `404` with `not_found` or `409` with `conflict` respectively, and invalid fields return `422` with `validation_failed`.

The mock provider returns a deterministic `mock_<idempotency_key>` provider reference. Verification records the provider outcome: `pending` payments become `paid` with `paid_at` set, or `failed` with a `failure_reason`. The mock provider treats payments as paid unless the idempotency key starts with `fail_`, in which case verification fails with the reason `Mock payment declined.`. Verifying an already `paid` payment returns it unchanged with `200 OK`, while verifying `failed`, `cancelled`, or `refunded` payments returns `409` with `conflict`. Payment state is independent of order status transitions. Cancelling a `pending` payment moves it to `cancelled`; cancelling any other status returns `409` with `conflict`. Other customers' payments return `404` with `not_found`.

Payment listings return payment objects in `data` with pagination metadata in `meta.pagination`. Supported query parameters are `page` (`1` to `1000000`, default `1`), `per_page` (`1` to `100`, default `20`), `status` (one of the five payment statuses), `order_id` (positive integer), `provider` (up to `32` characters), `sort_by` (`created_at`, `updated_at`, or `amount`, default `created_at`), and `sort_order` (`asc` or `desc`, default `desc`). Customer listings expose only payments owned by the authenticated customer. The administrative listing additionally supports `user_id` as a positive integer filter.

Administrative payment endpoints require an admin bearer token with `manage_payments` permission:

| Method | Path                                      | Authentication | Success  | Purpose                                      |
| ------ | ----------------------------------------- | -------------- | -------- | -------------------------------------------- |
| `GET`  | `/api/v1/admin/payments`                  | Admin bearer   | `200 OK` | List all payments with pagination and filters |
| `GET`  | `/api/v1/admin/payments/{id}`             | Admin bearer   | `200 OK` | Return any payment                           |
| `POST` | `/api/v1/admin/payments/{id}/verify`      | Admin bearer   | `200 OK` | Verify any pending payment with the provider |

Invalid path IDs return `422` with `validation_failed` and the `id` field, and invalid query parameters return field-level details under `validation_failed`.

### Analytics Endpoints

Administrative analytics endpoints require an admin bearer token with `view_analytics` permission:

| Method | Path                            | Authentication | Success  | Purpose                                     |
| ------ | ------------------------------- | -------------- | -------- | ------------------------------------------- |
| `GET`  | `/api/v1/admin/analytics`       | Admin bearer   | `200 OK` | Return aggregated store analytics           |

`GET /api/v1/admin/analytics` returns a report containing `sales_overview`, `revenue`, `order_statistics`, `payment_statistics`, `product_performance`, and `inventory_statistics`. Monetary values are two-decimal strings. `sales_overview` contains `total_orders`, `total_items_sold`, `total_customers`, `gross_sales`, and `average_order_value`: `gross_sales` sums the totals of non-cancelled orders, `average_order_value` divides gross sales by the non-cancelled order count rounded to the nearest cent, `total_items_sold` sums quantities in non-cancelled orders, and `total_customers` counts customer-role accounts. `revenue` contains `paid_payment_count`, `paid_revenue`, `pending_revenue`, and `refunded_amount` derived from payment records.

`order_statistics` lists every order status (`pending`, `confirmed`, `processing`, `shipped`, `delivered`, `cancelled`) with `order_count` and `total_amount`, and `payment_statistics` lists every payment status (`pending`, `paid`, `failed`, `cancelled`, `refunded`) with `payment_count` and `total_amount`, including statuses with zero records. `product_performance` lists up to five products with `product_id`, `product_name`, `product_sku`, `units_sold`, and `revenue` ranked by units sold in non-cancelled orders. `inventory_statistics` contains `total_products`, `active_products`, `total_on_hand`, `total_reserved`, `total_available`, `low_stock_products`, `out_of_stock_products`, and `inventory_value`, where low stock means available quantity is at or below the low-stock threshold, out of stock means available quantity is zero, and inventory value multiplies available quantity by current product price.

## Compatibility

- Error codes and envelope structure are part of the public API contract.
- New optional response fields and new error codes may be added within `/api/v1`.
- Existing fields are not removed or renamed within a version; breaking changes require a new API version.
- The complete endpoint contract is documented in OpenAPI during Phase 27.
