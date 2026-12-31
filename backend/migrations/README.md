# Database Migrations

Migration files are plain SQL files stored in this directory and applied in numeric sequence by the `nexcart_migrate` command.

## Naming

Use `NNNN_description.sql`, where `NNNN` is a zero-padded numeric sequence of at least four digits and `description` contains lowercase letters, digits, or underscores. Examples:

- `0001_create_roles_table.sql`
- `0002_create_users_table.sql`

Sequence numbers must be unique. Migrations are ordered by numeric sequence, not by filename text.

## Authoring Rules

- Migration files contain no comments, matching the repository no-comment policy.
- Each file may contain multiple SQL statements separated by semicolons. Semicolons inside single-quoted, double-quoted, or backtick-quoted values are preserved.
- Migration files are immutable once applied. The runner stores a SHA-256 checksum in `schema_migrations` and rejects checksum mismatches.
- Because MySQL data definition statements commit implicitly, a migration that fails midway can leave earlier statements applied without recording the migration. Keep migrations small and focused, and inspect database state before retrying a failed migration.
- Applied migrations are never edited or deleted. Correct mistakes with a new, higher-numbered migration.

## Current Migrations

| File                           | Description                                                    |
| ------------------------------ | -------------------------------------------------------------- |
| `0001_create_roles_table.sql`  | Creates the `roles` table with a unique role name              |
| `0002_create_users_table.sql`  | Creates the `users` table with role reference and unique email |
| `0003_create_addresses_table.sql` | Creates the `addresses` table owned by users                |
| `0004_seed_roles.sql`          | Inserts the initial `customer` and `admin` roles               |
| `0005_create_refresh_tokens_table.sql` | Creates the `refresh_tokens` table for hashed refresh tokens |
| `0006_create_categories_table.sql` | Creates the `categories` hierarchy table                   |
| `0007_create_products_table.sql` | Creates the `products` catalog table                       |
| `0008_create_product_images_table.sql` | Creates the `product_images` table owned by products   |
| `0009_create_inventory_items_table.sql` | Creates the `inventory_items` stock table per product  |
| `0010_create_inventory_adjustments_table.sql` | Creates the `inventory_adjustments` history table |
| `0011_seed_inventory_items.sql` | Creates zero-quantity inventory rows for existing products |
| `0012_create_carts_table.sql`  | Creates the `carts` table owned by users                    |
| `0013_create_cart_items_table.sql` | Creates the `cart_items` table owned by carts           |
| `0014_create_orders_table.sql` | Creates the `orders` table with status and shipping snapshots |
| `0015_create_order_items_table.sql` | Creates the `order_items` table with historical product snapshots |
| `0016_create_payments_table.sql` | Creates the `payments` table with statuses, provider references, and idempotency |

## Applying Migrations

The runner reads database connection settings from the same `NEXCART_DB_*` environment variables used by the backend and creates the `schema_migrations` table when it does not exist. Export the database variables, then run:

```bash
make migrate
```

The equivalent direct command is:

```bash
./build/bin/nexcart_migrate backend/migrations
```
