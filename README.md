# NexCart

NexCart is an omnichannel e-commerce platform for discovering, purchasing, and managing products across customer and administrative experiences. It is organized as a modular monolith with a modern C++ backend, relational MySQL storage, Redis-backed supporting services, and dedicated React applications for customers and administrators.

Phase 25 — Analytics is complete. The backend exposes `GET /api/v1/admin/analytics` for administrators with `view_analytics`, aggregating sales overview metrics, revenue and payment statistics, order status breakdowns, top product performance, and inventory health. The administration application provides a permission-protected analytics dashboard under `/analytics` with refresh, loading, error, retry, empty, and access-denied states, building on Phases 20 through 24.

Phase 24 — Admin Customer Management is complete. The administration application now provides a permission-protected customer module under `/customers` with URL-synchronized name and email search, role and account status filters, sorting, pagination, and customer account summaries. Customer detail pages under `/customers/{id}` display account metadata and allow administrators to update contact details, roles, and account status while preventing self-demotion and self-deactivation of the signed-in administrator. Loading, empty, error, not-found, validation, conflict, and forbidden states are handled explicitly across the module, building on the admin frontend foundation from Phase 20 and the product, inventory, and order modules from Phases 21 through 23.

Phase 23 — Admin Order Management is complete. The administration application now provides a permission-protected order module under `/orders` with URL-synchronized status and customer filters, sorting, pagination, and order summary details. Order detail pages under `/orders/{id}` display items, shipping addresses, totals, fulfillment status transitions, confirmation-protected cancellation, and permission-gated payment history with provider verification. Loading, empty, error, not-found, conflict, and forbidden states are handled explicitly across the module, building on the admin frontend foundation from Phase 20 and the product and inventory modules from Phases 21 and 22.

Phase 22 — Admin Inventory Management is complete. The administration application now provides a permission-protected inventory module under `/inventory` with URL-synchronized product and stock-status filters, sorting, pagination, product lookup details, and low-stock indicators. Inventory detail pages under `/inventory/{productId}` display on-hand, reserved, available, and threshold quantities, allow low-stock threshold updates and signed stock adjustments with conflict handling, and list paginated adjustment history. Loading, empty, error, not-found, and server validation states are handled explicitly across the module, building on the admin frontend foundation from Phase 20 and the product management module from Phase 21.

Phase 21 — Admin Product Management is complete. The administration application now provides a permission-protected product module under `/products` with URL-synchronized search, category, status, and price filters, sorting, pagination, and confirmation-protected deletion. Administrators can create and edit products with category assignment, pricing, visibility, and ordered image management for up to 20 images, and manage categories under `/products/categories` with search, status filtering, sorting, pagination, creation, editing, parent assignment, and deletion. Loading, empty, error, not-found, and server validation states are handled explicitly across the module, building on the admin frontend foundation from Phase 20.

Phase 20 — Admin Frontend Foundation is complete. The administration application under `frontend/admin` now provides a strict TypeScript and Vite foundation with Tailwind CSS, React Router, and a centralized typed API client that handles response envelopes, bearer tokens, single-retry token refresh, and session failures. Admin sign-in authenticates against the backend, verifies administrative access and permissions, rejects non-admin accounts, persists sessions under an admin-specific storage key, and revokes refresh tokens on sign-out. Protected administration routes redirect to sign-in with return paths, the desktop-oriented layout provides permission-aware navigation and a responsive shell, and the dashboard displays account details, backend health, granted permissions, and module entry points for upcoming phases.

Phase 19 — Customer Account is complete. The customer application now includes a profile page with editable contact details synchronized with the stored session, address management with create, edit, default selection, and deletion, a URL-synchronized order history with status filtering, sorting, and pagination, and order detail pages with delivery tracking and pending-order cancellation. Explicit loading, empty, error, retry, and not-found states cover the account areas.

Phase 18 — Customer Shopping Interface is complete. The customer application now provides a persistent cart with add-to-cart controls on product details, quantity controls, item removal, availability warnings, and server-synchronized totals. The checkout flow supports selecting a saved shipping address or creating one inline, validates address input, places the order, and shows a dedicated order confirmation page. Explicit loading, empty, error, and retry states cover the cart, checkout, and confirmation flows.

Phase 17 — Customer Product Interface is complete. The customer application now provides a responsive catalog homepage with categories, featured products, and search, a product listing page with URL-synchronized search, category, price, sorting, and pagination controls, and product detail pages with image galleries, descriptions, pricing, and SKU details. Explicit loading, empty, error, retry, and not-found states cover the catalog flows.

Phase 16 — Customer Authentication UI is complete. The customer application under `frontend/customer` now includes registration and sign-in pages, application-wide authentication state, protected account routes with post-login redirects, and persistent token management backed by browser storage. The centralized API client attaches bearer tokens, retries unauthorized requests once after refreshing the access token, and clears rejected sessions, while logout revokes the refresh token and clears the local session. The header reflects authentication state and exposes account navigation, and the protected account page displays the signed-in customer's details with a sign-out action, building on the customer frontend foundation from Phase 15 and the identity, authorization, user, category, catalog, inventory, cart, order, and payment foundations from earlier phases.

Phase 15 — Customer Frontend Foundation is complete. The customer application under `frontend/customer` runs on React, TypeScript in strict mode, Vite, and Tailwind CSS with a mobile-first layout, client-side routing, and a centralized typed API client that handles success and error envelopes, bearer tokens, authentication errors, and request cancellation. The foundation includes a responsive home page with an accessible backend health status card, a not-found route, and Vitest coverage for the API client and status card.

Phase 14 — Payment Foundation is complete. Payment records are stored in MySQL with idempotency keys, provider references, status tracking, and fixed-precision amounts. Customers initiate, list, inspect, verify, and cancel payments for their own pending orders under `/api/v1/payments`, while administrators list, inspect, and verify payments under `/api/v1/admin/payments` with `manage_payments` permission. A provider abstraction with a deterministic mock provider handles initiation and verification, and payment creation and status changes run inside row-locked transactions that reconcile against recorded payment state, building on the identity, authorization, user, category, catalog, inventory, cart, and order foundations from earlier phases.

## Platform Components

| Component            | Purpose                                                                                                  | Planned Technology                    |
| -------------------- | -------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| Customer Application | Responsive product browsing, cart, checkout, account management, and an installable Android-friendly PWA | React, TypeScript, Vite, Tailwind CSS |
| Admin Dashboard      | Desktop-oriented product, inventory, order, customer, and analytics management                           | React, TypeScript, Vite, Tailwind CSS |
| Backend API          | RESTful API for identity, catalog, inventory, cart, orders, payments, and analytics                      | C++23, Drogon, Drogon ORM             |
| Primary Database     | Transactional system of record                                                                           | MySQL 8                               |
| Supporting Services  | Ephemeral state, caching, and rate-limiting support                                                      | Redis                                 |
| Edge and Delivery    | Static asset delivery and API reverse proxy                                                              | Nginx, Docker, Docker Compose         |
| Build and Automation | Compilation, testing, linting, and delivery workflows                                                    | CMake, GoogleTest, GitHub Actions     |

## Repository Layout

```text
.
├── .clang-format
├── .editorconfig
├── .env.example
├── .gitattributes
├── .gitignore
├── CMakeLists.txt
├── Makefile
├── README.md
├── backend/
│   ├── CMakeLists.txt
│   ├── config/
│   ├── include/nexcart/
│   │   ├── application/
│   │   ├── config/
│   │   ├── core/
│   │   ├── domain/
│   │   ├── http/
│   │   └── infrastructure/
│   ├── migrations/
│   │   ├── 0001_create_roles_table.sql
│   │   ├── 0002_create_users_table.sql
│   │   ├── 0003_create_addresses_table.sql
│   │   ├── 0004_seed_roles.sql
│   │   ├── 0005_create_refresh_tokens_table.sql
│   │   ├── 0006_create_categories_table.sql
│   │   ├── 0007_create_products_table.sql
│   │   ├── 0008_create_product_images_table.sql
│   │   ├── 0009_create_inventory_items_table.sql
│   │   ├── 0010_create_inventory_adjustments_table.sql
│   │   ├── 0011_seed_inventory_items.sql
│   │   ├── 0012_create_carts_table.sql
│   │   ├── 0013_create_cart_items_table.sql
│   │   ├── 0014_create_orders_table.sql
│   │   ├── 0015_create_order_items_table.sql
│   │   ├── 0016_create_payments_table.sql
│   │   └── README.md
│   ├── src/
│   │   ├── application/
│   │   ├── config/
│   │   ├── core/
│   │   ├── domain/
│   │   ├── http/
│   │   ├── infrastructure/
│   │   └── main.cpp
│   └── tests/
│       └── unit/
├── docs/
│   ├── api-conventions.md
│   ├── architecture.md
│   ├── database.md
│   ├── development-conventions.md
│   └── roadmap.md
├── frontend/
│   ├── admin/
│   └── customer/
│       ├── public/
│       ├── src/
│       │   ├── account/
│       │   ├── api/
│       │   ├── app/
│       │   ├── auth/
│       │   ├── cart/
│       │   ├── catalog/
│       │   ├── checkout/
│       │   ├── components/
│       │   ├── config/
│       │   ├── hooks/
│       │   ├── pages/
│       │   ├── styles/
│       │   ├── test/
│       │   └── main.tsx
│       ├── .env.example
│       ├── eslint.config.js
│       ├── index.html
│       ├── package.json
│       ├── tsconfig.json
│       └── vite.config.ts
├── infra/
│   ├── docker/
│   └── nginx/
└── .github/
    └── workflows/
```

The `backend` directory holds the C++ API, its tests, configuration templates, and database migrations. The `frontend` directory separates the customer and admin applications so each can evolve and be deployed independently. The `infra` directory contains container, proxy, and deployment definitions. The `.github/workflows` directory holds continuous integration and delivery pipelines.

## Documentation

- [Architecture](docs/architecture.md) describes system boundaries, backend layers, module boundaries, data ownership, and deployment topology.
- [API Conventions](docs/api-conventions.md) defines response envelopes, error codes, HTTP status mappings, and error-handling rules.
- [Database Infrastructure](docs/database.md) documents MySQL configuration, health checks, and the migration runner.
- [Development Conventions](docs/development-conventions.md) defines coding standards, the no-comment policy, Git workflow, validation gates, and testing expectations.
- [Roadmap](docs/roadmap.md) lists every delivery phase, its scope, and its commit message.

## Development Approach

NexCart is delivered through sequential, independently reviewable phases. Every phase follows the same lifecycle: inspect, plan, implement, validate, commit, push, and report. Work on the next phase begins only after the current phase is validated, pushed, and explicitly approved.

Core rules:

- One logical feature per commit, using Conventional Commits without scopes.
- No comments in source code, SQL, or configuration files.
- Automated validation before every commit: formatting, linting, build, tests, and diff review.
- No secrets, credentials, or generated build artifacts in version control.
- Database integrity, authentication, authorization, and input validation are designed into each feature rather than added later.

## Getting Started

### Backend Prerequisites

- CMake 3.25 or newer.
- A C++23-capable compiler supported by CMake, such as GCC 13 or newer or Clang 17 or newer.
- Drogon 1.9 or newer with its development dependencies discoverable by CMake.
- GoogleTest with CMake package configuration for backend unit tests.
- OpenSSL development libraries.
- Argon2 development library (`libargon2`) for password hashing.
- A running MySQL 8 server for database-backed runs and migrations.
- `curl` for the backend startup and error-envelope smoke tests.

### Build and Test the Backend

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Equivalent Makefile shortcuts are available:

```bash
make build
make test
```

Compiler warnings are treated as errors by default. Pass `-DNEXCART_WARNINGS_AS_ERRORS=OFF` to CMake to disable this behavior for a local build.

### Run the Backend

```bash
NEXCART_HOST=0.0.0.0 NEXCART_PORT=8080 NEXCART_THREADS=0 \
NEXCART_DB_HOST=127.0.0.1 NEXCART_DB_PORT=3306 NEXCART_DB_NAME=nexcart \
NEXCART_DB_USER=nexcart NEXCART_DB_PASSWORD=replace-with-database-password \
NEXCART_JWT_SECRET=replace-with-random-jwt-secret-at-least-32-characters \
./build/bin/nexcart_backend
```

Alternatively, export the variables (see `.env.example`) and run `make run PORT=8080`. Configuration is loaded from the environment at startup and invalid values stop the process before it binds a socket. Database variables are documented in [Database Infrastructure](docs/database.md).

| Variable          | Default   | Valid Values                                                       |
| ----------------- | --------- | ------------------------------------------------------------------ |
| `NEXCART_HOST`    | `0.0.0.0` | Non-empty host without whitespace                                  |
| `NEXCART_PORT`    | `8080`    | Integer from `1` to `65535`                                        |
| `NEXCART_THREADS` | `0`       | Integer from `0` to `1024`; `0` lets Drogon use the CPU core count |

Authentication settings are validated at startup as well:

| Variable                            | Default   | Valid Values                                                      |
| ----------------------------------- | --------- | ----------------------------------------------------------------- |
| `NEXCART_JWT_SECRET`                | none      | Required; `32` to `256` characters without whitespace or control characters |
| `NEXCART_JWT_ACCESS_TTL_SECONDS`    | `900`     | Integer from `60` to `86400`                                      |
| `NEXCART_REFRESH_TOKEN_TTL_SECONDS` | `2592000` | Integer from `300` to `31536000`                                  |

Empty optional values are treated as unset and use defaults. `GET /api/v1/health` reports database connectivity. Authentication routes live under `/api/v1/auth`, authorization routes under `/api/v1/admin/access` and `/api/v1/customer/access`, customer profile and address routes under `/api/v1/users/me`, administrative user management routes under `/api/v1/admin/users`, public category browsing under `/api/v1/categories`, administrative category management under `/api/v1/admin/categories`, public product catalog browsing under `/api/v1/products`, administrative product management under `/api/v1/admin/products`, administrative inventory management under `/api/v1/admin/inventory`, customer shopping cart routes under `/api/v1/cart`, customer order routes under `/api/v1/orders`, administrative order management under `/api/v1/admin/orders`, customer payment routes under `/api/v1/payments`, administrative payment management under `/api/v1/admin/payments`, and administrative analytics under `/api/v1/admin/analytics`, as documented in [API Conventions](docs/api-conventions.md); unmatched requests receive the standard JSON `not_found` error envelope.

### Database and Migrations

Export the database environment variables (see `.env.example` for all settings), then apply pending migrations:

```bash
make migrate
```

Or invoke `./build/bin/nexcart_migrate backend/migrations` directly. The runner creates the `schema_migrations` table when needed, validates checksums of applied migrations, and applies pending files in numeric order. See [Database Infrastructure](docs/database.md) and `backend/migrations/README.md` for conventions and limitations.

After the backend is running, database connectivity can be verified with:

```bash
curl http://127.0.0.1:8080/api/v1/health
```

### Customer Frontend

Prerequisites: Node.js 22 or newer and npm.

The customer application lives in `frontend/customer` and uses React, TypeScript, Vite, and Tailwind CSS. API access goes through the centralized client in `src/api`, while routes, layout, hooks, authentication state, catalog helpers, and pages live under `src/app`, `src/components`, `src/hooks`, `src/auth`, `src/catalog`, and `src/pages`. During development, Vite proxies `/api` requests to `http://127.0.0.1:8080`.

Registration is available at `/register` and sign-in at `/login`. The `/account` route is protected and redirects unauthenticated visitors to `/login`, returning them to their original destination after authentication. Sessions persist in browser storage, expired access tokens are refreshed once automatically on unauthorized responses, and sign-out revokes the refresh token before clearing the local session. Tests cover the API client, session store, form validation, and complete authentication flows.

The catalog is available at `/products`, with search, category, price, sorting, and pagination state synchronized to the URL. Product details live at `/products/{id}` with an image gallery and full product metadata. The homepage presents active categories, featured products, catalog search, and backend health status.

Authenticated customers can add products to their cart from product details, manage quantities and removals at `/cart`, choose or create a shipping address at `/checkout`, and view the resulting order at `/orders/{id}/confirmation`. The header displays the current cart quantity and protected shopping routes redirect unauthenticated visitors to sign in. Signed-in customers manage their profile at `/account`, saved addresses at `/account/addresses`, order history at `/account/orders`, and individual orders with tracking and cancellation at `/account/orders/{id}`. Profile updates synchronize with the stored session, and all account sections share the protected account layout.

```bash
cd frontend/customer
npm install
npm run dev
```

Run the frontend validation gates with:

```bash
npm run typecheck
npm run lint
npm test
npm run build
```

`VITE_API_BASE_URL` configures the API base URL and defaults to `/api/v1`, as shown in `frontend/customer/.env.example`.

### Admin Dashboard

Prerequisites: Node.js 22 or newer and npm.

The admin application lives in `frontend/admin` and uses React, TypeScript, Vite, and Tailwind CSS. API access goes through the centralized client in `src/api`, while routing, layout, authentication state, permission helpers, and pages live under `src/app`, `src/components`, `src/auth`, `src/admin`, and `src/pages`. During development, Vite serves the dashboard on port `5174` and proxies `/api` requests to `http://127.0.0.1:8080`.

Administrator sign-in is available at `/login`. Successful authentication verifies access through `/api/v1/admin/access` and redirects to the originally requested page or the dashboard. Sessions persist in browser storage under an admin-specific key, expired access tokens are refreshed once automatically on unauthorized responses, sign-out revokes the refresh token before clearing the local session, and customer accounts are rejected. The dashboard at `/` shows the signed-in administrator, backend health, granted permissions, and permission-aware navigation to the implemented product catalog, inventory, order, customer, and analytics modules. All administration routes are protected and redirect unauthenticated visitors to `/login`, and module routes require the matching permission from the admin access response.

Product management is available at `/products` for administrators with `manage_products`. The listing provides URL-synchronized search, category, status, and price filters, sorting, pagination, and confirmation-protected deletion. Products are created at `/products/new` and edited at `/products/{id}/edit` with category assignment, pricing, visibility, and ordered image management for up to 20 images. Category management at `/products/categories` requires `manage_categories` and supports search, status filtering, sorting, pagination, creation, editing, parent assignment, and deletion.

Inventory management is available at `/inventory` for administrators with `manage_inventory`. The overview provides URL-synchronized product ID and stock-status filters, sorting, pagination, product lookup details, and low-stock indicators. Each product's inventory detail page at `/inventory/{productId}` shows on-hand, reserved, available, and low-stock threshold quantities, supports low-stock threshold updates and signed stock adjustments, and lists paginated stock adjustment history.

Order management is available at `/orders` for administrators with `manage_orders`. The overview provides URL-synchronized status and customer ID filters, sorting, pagination, and customer order summaries. Order detail pages at `/orders/{id}` display order summaries, items, shipping addresses, totals, fulfillment status transitions, confirmation-protected cancellation, and paginated payment records with verification for administrators who also hold `manage_payments`.

Customer management is available at `/customers` for administrators with `manage_users`. The overview provides URL-synchronized search across names and email addresses, role and account status filters, sorting, pagination, and customer account summaries. Customer detail pages at `/customers/{id}` display account metadata and support contact detail updates, role assignment, and account activation or deactivation, while the signed-in administrator's own role and account status remain protected.

Analytics is available at `/analytics` for administrators with `view_analytics`. The dashboard presents sales overview metrics, revenue and payment status statistics, order status totals, top product performance, and inventory health statistics, with explicit loading, error, retry, empty, and access-denied states.

```bash
cd frontend/admin
npm install
npm run dev
```

Run the admin validation gates with:

```bash
npm run typecheck
npm run lint
npm test
npm run build
```

`VITE_API_BASE_URL` configures the API base URL and defaults to `/api/v1`, as shown in `frontend/admin/.env.example`.

Containerized orchestration is introduced in Phase 30.
