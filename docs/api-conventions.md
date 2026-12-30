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

## Compatibility

- Error codes and envelope structure are part of the public API contract.
- New optional response fields and new error codes may be added within `/api/v1`.
- Existing fields are not removed or renamed within a version; breaking changes require a new API version.
- The complete endpoint contract is documented in OpenAPI during Phase 27.
