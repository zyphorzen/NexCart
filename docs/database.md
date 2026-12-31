# Database Infrastructure

## Overview

NexCart uses MySQL 8 as its transactional system of record. The backend connects through Drogon ORM using a configured connection pool with the `utf8mb4` character set. Database connectivity is validated by a health endpoint, and schema changes are applied through the `nexcart_migrate` runner.

## Database Configuration

Database connection settings are loaded by the `config` module from `NEXCART_DB_*` environment variables and validated at startup. Invalid values stop both the backend and migration runner before they connect.

| Variable                    | Default     | Valid Values                                                       |
| --------------------------- | ----------- | ------------------------------------------------------------------ |
| `NEXCART_DB_HOST`           | `127.0.0.1` | Host name or address without whitespace                           |
| `NEXCART_DB_PORT`           | `3306`      | Integer from `1` to `65535`                                       |
| `NEXCART_DB_NAME`           | `nexcart`   | Letter or underscore followed by letters, digits, or underscores; maximum 64 characters |
| `NEXCART_DB_USER`           | `nexcart`   | 1 to 32 characters without whitespace or control characters       |
| `NEXCART_DB_PASSWORD`       | none        | Required; must not be empty                                       |
| `NEXCART_DB_CONNECTIONS`    | `10`        | Integer from `1` to `64`                                          |
| `NEXCART_DB_TIMEOUT_SECONDS`| `5`         | Integer from `1` to `300`                                         |

Empty optional values are treated as unset and use defaults. The password is mandatory and is never logged. The repository includes `.env.example` with placeholder values; load the variables into the process environment before starting the backend or running migrations.

## Connection Pool

`make_mysql_config` maps the typed database configuration to `drogon::orm::MysqlConfig`:

- Client name: `default`
- Character set: `utf8mb4`
- Fast client: disabled
- Pool size: `NEXCART_DB_CONNECTIONS`
- Query timeout: `NEXCART_DB_TIMEOUT_SECONDS`
- Reconnect interval: 1 second

The backend registers the pool with Drogon at startup. The pool reconnects automatically while the database is unavailable; database-backed requests fail explicitly instead of using stale data.

## Health Check

`GET /api/v1/health` verifies database connectivity by executing `SELECT 1`.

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

When the check fails or times out, the endpoint returns `503 Service Unavailable` using the standard error envelope:

```json
{
  "success": false,
  "error": {
    "code": "service_unavailable",
    "message": "The service is temporarily unavailable."
  }
}
```

The database error is logged server-side without exposing connection details to the client.

## User Schema

Phase 05 introduces the identity tables in `backend/migrations`:

| Migration                      | Purpose                                                                 |
| ------------------------------ | ----------------------------------------------------------------------- |
| `0001_create_roles_table.sql`  | Creates `roles` with a unique `name` and non-empty name check          |
| `0002_create_users_table.sql`  | Creates `users` linked to `roles` with a unique `email` and active flag |
| `0003_create_addresses_table.sql` | Creates `addresses` linked to `users` with cascade delete            |
| `0004_seed_roles.sql`          | Seeds the `customer` and `admin` roles                                  |
| `0005_create_refresh_tokens_table.sql` | Creates hashed refresh tokens linked to `users`                 |

Relationships and constraints:

- `roles` has one row per role; `name` is unique and required.
- `users.role_id` references `roles.id` with `ON DELETE RESTRICT` and `ON UPDATE CASCADE`. Each user has exactly one role.
- `users.email` is unique and case-insensitive under the `utf8mb4_0900_ai_ci` collation. Passwords are stored only as `password_hash`.
- `addresses.user_id` references `users.id` with `ON DELETE CASCADE` and `ON UPDATE CASCADE`, and is indexed by `idx_addresses_user_id`. The application updates `is_default` flags transactionally with per-user locking so a customer with addresses always has exactly one default address.
- `users` indexes `role_id` through `idx_users_role_id`, and `roles` enforces unique names through `uq_roles_name`.
- `refresh_tokens.user_id` references `users.id` with `ON DELETE CASCADE` and `ON UPDATE CASCADE`, indexed by `idx_refresh_tokens_user_id`. Token values are stored only as SHA-256 hashes in `token_hash`, which is unique through `uq_refresh_tokens_token_hash`.
- `refresh_tokens` records `expires_at` and `revoked_at` to support expiry checks, rotation, and logout revocation. The `idx_refresh_tokens_expires_at` index supports expiry maintenance queries.
- Boolean flags such as `is_active` and `is_default` are restricted to `0` or `1`, and required text fields reject empty or whitespace-only values.
- All tables use InnoDB, `utf8mb4`, and UTC `TIMESTAMP` columns for `created_at` and `updated_at`.

## Category Schema

Phase 09 adds the category hierarchy in `backend/migrations`:

| Migration                          | Purpose                                                               |
| ---------------------------------- | --------------------------------------------------------------------- |
| `0006_create_categories_table.sql` | Creates `categories` with a self-referencing parent and unique slugs  |

Relationships and constraints:

- `categories.parent_id` references `categories.id` with `ON DELETE RESTRICT` and `ON UPDATE CASCADE`, indexed by `idx_categories_parent_id`. Deleting a category with children is rejected by the database and the application.
- `categories.name` and `categories.slug` are unique under the `utf8mb4_0900_ai_ci` collation and must be non-empty after trimming.
- `is_active` is restricted to `0` or `1` and indexed by `idx_categories_is_active` for public visibility queries.
- A check constraint prevents a category from referencing itself as its parent, and the application validates parent existence and rejects hierarchy cycles on every create and update.

## Product Catalog Schema

Phase 10 adds the product catalog tables in `backend/migrations`:

| Migration                               | Purpose                                                                 |
| --------------------------------------- | ----------------------------------------------------------------------- |
| `0007_create_products_table.sql`        | Creates `products` with category reference, unique slug and SKU, and price |
| `0008_create_product_images_table.sql`  | Creates `product_images` with ordered image records owned by products   |

Relationships and constraints:

- `products.category_id` references `categories.id` with `ON DELETE RESTRICT` and `ON UPDATE CASCADE`, indexed by `idx_products_category_id`. Categories still referenced by products cannot be deleted.
- `products.slug` and `products.sku` are unique under the `utf8mb4_0900_ai_ci` collation. Required text fields reject empty or whitespace-only values.
- `products.price` uses `DECIMAL(12,2)` with a non-negative check constraint, storing monetary amounts without floating-point rounding.
- `products.is_active` is restricted to `0` or `1` and indexed by `idx_products_is_active` for public catalog visibility queries.
- `product_images.product_id` references `products.id` with `ON DELETE CASCADE` and `ON UPDATE CASCADE`, indexed by `idx_product_images_product_id`. Image ordering uses `sort_order`, and image URLs and optional alt text reject empty or whitespace-only values.

## Inventory Schema

Phase 11 adds the inventory tables in `backend/migrations`:

| Migration                                       | Purpose                                                              |
| ----------------------------------------------- | -------------------------------------------------------------------- |
| `0009_create_inventory_items_table.sql`         | Creates `inventory_items` with per-product stock and reserved amounts |
| `0010_create_inventory_adjustments_table.sql`   | Creates `inventory_adjustments` with adjustment audit history         |
| `0011_seed_inventory_items.sql`                 | Creates zero-quantity inventory rows for existing products           |

Relationships and constraints:

- `inventory_items.product_id` references `products.id` with `ON DELETE CASCADE` and `ON UPDATE CASCADE`, and is unique through `uq_inventory_items_product_id`. Each product has at most one inventory record, and deleting a product removes its inventory and adjustment history.
- `quantity_on_hand` and `quantity_reserved` are unsigned integers that reject negative values at the database boundary. `chk_inventory_items_reserved_not_exceed_on_hand` prevents reserved stock from exceeding on-hand stock.
- `low_stock_threshold` defaults to `0`; an item is considered low stock when available quantity (`quantity_on_hand - quantity_reserved`) is less than or equal to the threshold.
- `inventory_adjustments.product_id` references `products.id` with `ON DELETE CASCADE` and `ON UPDATE CASCADE`, indexed by `idx_inventory_adjustments_product_id`. Adjustments record the signed `delta`, before and after on-hand quantities, an optional non-empty `reason`, and `created_at`, with `created_at` indexed for history queries.
- `chk_inventory_adjustments_delta_non_zero` rejects zero-delta adjustment rows. Adjustment writes and stock reservations execute in transactions with `SELECT ... FOR UPDATE` row locks so concurrent purchases cannot reserve more than the available quantity.

## Shopping Cart Schema

Phase 12 adds the shopping cart tables in `backend/migrations`:

| Migration                            | Purpose                                                         |
| ------------------------------------ | --------------------------------------------------------------- |
| `0012_create_carts_table.sql`        | Creates `carts` with one persistent cart per user              |
| `0013_create_cart_items_table.sql`   | Creates `cart_items` with product references and quantities     |

Relationships and constraints:

- `carts.user_id` references `users.id` with `ON DELETE CASCADE` and `ON UPDATE CASCADE`, and is unique through `uq_carts_user_id`. Each user owns at most one cart, and deleting a user removes the cart and its items.
- `cart_items.cart_id` references `carts.id` with `ON DELETE CASCADE` and `ON UPDATE CASCADE`, indexed by `idx_cart_items_cart_id`.
- `cart_items.product_id` references `products.id` with `ON DELETE RESTRICT` and `ON UPDATE CASCADE`, indexed by `idx_cart_items_product_id`. Products referenced by a cart item cannot be deleted.
- `uq_cart_items_cart_product` prevents duplicate product lines within a cart, so adding an existing product increments its quantity instead of creating a second row.
- `chk_cart_items_quantity_positive` and `chk_cart_items_quantity_maximum` restrict quantities to the range `1` to `1000000`. Cart item writes lock the parent cart row inside transactions so concurrent additions cannot exceed available stock.

## Order Schema

Phase 13 adds the order tables in `backend/migrations`:

| Migration                            | Purpose                                                                 |
| ------------------------------------ | ----------------------------------------------------------------------- |
| `0014_create_orders_table.sql`       | Creates `orders` with status, totals, and shipping address snapshot     |
| `0015_create_order_items_table.sql`  | Creates `order_items` with product detail and pricing snapshots         |

Relationships and constraints:

- `orders.user_id` references `users.id` with `ON DELETE RESTRICT` and `ON UPDATE CASCADE`, indexed by `idx_orders_user_id`. Orders preserve historical ownership and cannot be orphaned by account deletion.
- `orders.status` is restricted by `chk_orders_status_valid` to `pending`, `confirmed`, `processing`, `shipped`, `delivered`, or `cancelled`, and is indexed by `idx_orders_status` for filtered listings. `idx_orders_created_at` supports chronological order history queries.
- Order monetary fields use `DECIMAL(18,2)` with non-negative check constraints. `unit_price` stores the catalog price at checkout time, and `line_total` is constrained to equal `unit_price * quantity` with a quantity range of `1` to `1000000`.
- Shipping address fields are snapshotted onto the order so later address edits or deletions do not alter historical order records.
- `order_items.order_id` references `orders.id` with `ON DELETE CASCADE` and `ON UPDATE CASCADE`, indexed by `idx_order_items_order_id`. `order_items.product_id` references `products.id` with `ON DELETE RESTRICT` and `ON UPDATE CASCADE`, indexed by `idx_order_items_product_id`, preserving product history and preventing deletion of ordered products.
- `uq_order_items_order_product` ensures each order contains at most one line per product. Order creation, cart clearing, and stock reservation execute inside a single row-locked transaction, and cancellation releases previously reserved stock inside a row-locked transaction.

## Payment Schema

Phase 14 adds the payment records in `backend/migrations`:

| Migration                         | Purpose                                                              |
| --------------------------------- | -------------------------------------------------------------------- |
| `0016_create_payments_table.sql`  | Creates `payments` with order ownership, status, idempotency, and provider references |

Relationships and constraints:

- `payments.order_id` references `orders.id` with `ON DELETE RESTRICT` and `ON UPDATE CASCADE`, indexed by `idx_payments_order_id`. Payment records preserve financial history and cannot be orphaned by order deletion.
- `payments.user_id` references `users.id` with `ON DELETE RESTRICT` and `ON UPDATE CASCADE`, indexed by `idx_payments_user_id`. Storing the owner supports ownership checks and per-customer idempotency without joining through orders on every access.
- `uq_payments_user_idempotency_key` ensures each customer's idempotency key maps to a single payment record, allowing repeated requests to return the recorded payment instead of creating duplicates.
- `payments.status` is restricted by `chk_payments_status_valid` to `pending`, `paid`, `failed`, `cancelled`, or `refunded`, and is indexed by `idx_payments_status` for filtered listings. `idx_payments_created_at` supports chronological payment queries.
- Payment amounts use `DECIMAL(18,2)` with a non-negative check constraint, and `currency` is a three-character code. Provider names and references must be non-empty, `idempotency_key` must be non-empty, and an optional `failure_reason` cannot be blank.
- Payment creation, idempotency lookups, active-payment checks, and status transitions execute inside row-locked transactions so concurrent requests reconcile against recorded payment state.

## Migrations

Migration files live in `backend/migrations` and follow the `NNNN_description.sql` naming convention. The project-level rules are documented in `backend/migrations/README.md`. The `nexcart_migrate` executable applies pending migrations and tracks them in the `schema_migrations` table.

### Runner Behavior

- Ordered by numeric sequence parsed from the filename prefix, not by filename text.
- Rejects invalid filenames, duplicate sequence numbers, empty migrations, and unreadable files before touching the database.
- Creates `schema_migrations` with `version`, `checksum`, and `applied_at` columns when it does not exist.
- Computes a SHA-256 checksum for every migration file.
- Verifies that every already-applied migration still exists locally with the same checksum, rejecting drift before applying new migrations.
- Splits each file into SQL statements on semicolons outside single-quoted, double-quoted, or backtick-quoted values.
- Executes pending migrations in order and records each migration only after all of its statements succeed.
- Uses a single database connection so the migration run is sequential.

Run pending migrations with `make migrate` after exporting the `NEXCART_DB_*` variables, or invoke the binary directly:

```bash
./build/bin/nexcart_migrate backend/migrations
```

The command exits with a non-zero status and an actionable message when configuration, files, checksums, or SQL execution fail.

### MySQL DDL Considerations

MySQL data definition statements commit implicitly. If a migration contains multiple DDL statements and a later statement fails, earlier statements may already be applied while the migration is not recorded. Keep migrations small and focused, review generated SQL, and inspect database state before retrying a failed migration. Applied migration files are immutable; corrections are introduced through new, higher-numbered migrations.
