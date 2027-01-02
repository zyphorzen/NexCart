# NexCart Architecture

## Purpose

This document establishes the target architecture, system boundaries, and shared vocabulary for NexCart. Details that belong to a specific capability are finalized in the phase that introduces that capability, while this document remains the reference for how the pieces fit together.

## System Overview

NexCart consists of four deployable concerns:

1. The customer application delivers the responsive shopping experience and serves as the Android-friendly Progressive Web App.
2. The admin dashboard delivers desktop-oriented catalog, inventory, order, customer, payment, and analytics administration.
3. The backend API exposes versioned REST endpoints and owns all business rules, authentication, authorization, and transactional workflows.
4. Data and infrastructure services provide relational persistence, ephemeral state, edge routing, and container orchestration.

```text
Customer PWA ------+
                   +--> Nginx --> Backend API --> MySQL 8
Admin Dashboard ---+                  |
                                      +--> Redis
```

Nginx delivers the built frontend applications and proxies API traffic to the backend. The backend is the only component that connects to MySQL and Redis. Both frontend applications communicate exclusively with the backend API.

## Repository Boundaries

- `backend` contains the C++23 source, headers, configuration templates, migrations, and tests for the API.
- `frontend/customer` contains the customer web application.
- `frontend/admin` contains the admin dashboard application.
- `infra` contains Docker, Docker Compose, and Nginx definitions.
- `docs` contains architecture, conventions, roadmap, and API documentation.
- `.github/workflows` contains continuous integration and delivery pipelines.

Frontend applications do not import source files from each other. Shared frontend behavior is extracted only when real duplication justifies a shared package. Infrastructure definitions contain no business logic. Documentation changes accompany behavior changes that affect architecture, conventions, or API contracts.

## Backend Architecture

The backend follows a modular, layered architecture within a single deployable service. The foundation introduced in Phase 03 establishes the directory layout, layer contracts, configuration boundary, centralized error model, and API response conventions used by every later module.

### Source Layout

```text
backend/
├── CMakeLists.txt
├── config/
├── include/nexcart/
│   ├── application/
│   ├── config/
│   ├── core/
│   ├── domain/
│   ├── http/
│   └── infrastructure/
├── migrations/
├── src/
│   ├── application/
│   ├── config/
│   ├── core/
│   ├── domain/
│   ├── http/
│   ├── infrastructure/
│   └── main.cpp
└── tests/
    ├── unit/
    ├── api_error_smoke_test.sh
    └── startup_smoke_test.sh
```

`src/main.cpp` is the composition root. It loads validated configuration, registers centralized HTTP error handling, and starts the Drogon listener. It contains no business rules.

### Layers

- Presentation layer (`include/nexcart/http`, `src/http`): Drogon controllers, route registration, request decoding, response encoding, authentication middleware, validation at the HTTP boundary, API envelope construction, and centralized error and exception handlers.
- Application layer (`include/nexcart/application`, `src/application`): use-case services that orchestrate workflows, enforce authorization, manage transaction boundaries, and coordinate domain objects and infrastructure interfaces.
- Domain layer (`include/nexcart/domain`, `src/domain`): entities, value objects, business rules, repository interfaces, and provider abstractions. Domain code depends only on the C++ standard library and shared `core` primitives.
- Infrastructure layer (`include/nexcart/infrastructure`, `src/infrastructure`): adapters that implement application and domain contracts, including Drogon ORM repositories, MySQL access, Redis integration, JWT and password hashing implementations, payment provider adapters, and logging adapters.
- Shared foundation: `include/nexcart/config` provides typed environment configuration, `include/nexcart/core` provides stable error primitives, and `src/main.cpp` wires the layers together.

Dependencies point inward. The presentation layer depends on application and domain contracts. The application layer depends on domain contracts and shared `core` types. Infrastructure implements contracts defined by the application and domain layers. Domain code has no outward dependencies. Domain and application headers do not include Drogon, MySQL, Redis, or other infrastructure headers. The composition root is the only place that wires infrastructure adapters to application services and HTTP routes.

### Modules

Backend modules align with business capabilities:

- Identity and authentication
- Users, profiles, roles, and addresses
- Catalog and categories
- Inventory
- Shopping cart
- Orders
- Payments
- Analytics

Each capability owns its data and behavior. Inside each layer, a module owns a subdirectory named after the capability, such as `include/nexcart/application/cart`, `include/nexcart/domain/cart`, or `src/infrastructure/mysql/cart`. Public contracts are exposed through the module's application or domain headers, while persistence and framework adapters remain private to infrastructure.

Modules coordinate through explicit application service interfaces instead of including another module's infrastructure headers, reaching into another module's repositories, or writing directly to another module's tables. Cross-module workflows, such as checkout, are owned by the application layer and executed inside a single database transaction when consistency requires it.

### Cross-Cutting Concerns

- Configuration is read from environment variables only by the `config` module and returned as a typed `AppConfig`. Invalid configuration stops startup before the HTTP listener binds. Code outside the `config` module does not call `std::getenv` directly.
- Expected failures use `nexcart::core::AppError` with a stable `ErrorCode`. The HTTP layer maps errors to status codes and the standard error envelope. Framework errors and uncaught exceptions use the same envelope, and unexpected exception details are logged without being returned to clients.
- API envelopes, error codes, and status mappings are specified in [API Conventions](api-conventions.md).
- Authentication uses Argon2id password hashes, signed HS256 JWT access tokens, and SHA-256 hashed refresh tokens with rotation and revocation stored in MySQL.
- Authorization uses role-based access control with `customer` and `admin` roles and a central domain permission policy. It is enforced by route middleware and application services rather than only at routes, returning `403` with the `forbidden` code when a role lacks a required permission.
- Logging is structured and never records passwords, tokens, or other sensitive values.
- Database access is parameterized through the ORM or prepared statements.

## Data Architecture

MySQL 8 is the transactional system of record. The schema is normalized, uses primary keys, foreign keys, unique constraints, check constraints where appropriate, and indexes aligned with query patterns. The backend connects through a typed `DatabaseConfig` and a Drogon ORM connection pool using `utf8mb4`. Schema changes are applied through ordered, immutable migrations tracked by the `nexcart_migrate` runner in a `schema_migrations` table with SHA-256 checksums. Database connectivity is exposed through the `GET /api/v1/health` endpoint. Detailed configuration, health, and migration rules are documented in [Database Infrastructure](database.md).

Key data rules:

- Monetary values use fixed-precision decimal columns rather than floating-point types.
- Stock changes execute inside transactions with row-level locking to prevent overselling under concurrency.
- Address default changes execute inside transactions with per-user row locking so exactly one default address is maintained whenever a customer has addresses.
- Category hierarchies reject self-parenting and cycles in the application layer, and `ON DELETE RESTRICT` prevents deleting categories that still have children.
- Product catalog records store prices as `DECIMAL(12,2)`, reference categories with restrictive deletes, and keep ordered images in a child table that cascades with the product.
- Inventory items maintain per-product on-hand and reserved quantities with low-stock thresholds and cascade with the product, while inventory adjustments record a transactional audit history of signed stock changes.
- Each user owns at most one persistent cart with unique product lines, quantities restricted to `1` through `1000000`, and line totals and subtotals calculated from current catalog prices and inventory availability.
- Order records preserve the price, product, and shipping address information required for historical accuracy, while checkout creates orders, reserves stock, and clears the cart inside one locked transaction and cancellation releases reserved stock. Order statuses follow an explicit transition policy from `pending` through `confirmed`, `processing`, `shipped`, and `delivered` or `cancelled`.
- Payment operations are idempotent and reconciled against recorded payment state.
- Timestamps are stored in UTC.
- Referential integrity is enforced by the database in addition to application validation.

Redis provides ephemeral and supporting capabilities such as caching, token-related state, and rate-limit counters. Redis is never the authoritative source for users, catalog, inventory, orders, or payments. Any Redis-backed feature must degrade safely or fail explicitly when Redis is unavailable.

## API Design Baseline

The API is RESTful and exchanges JSON. Versioned routes are grouped under `/api/v1`. Collection resources use plural nouns, and state changes use explicit action sub-resources when a state transition cannot be represented cleanly by standard HTTP methods.

- Requests and responses follow [API Conventions](api-conventions.md): successful responses use a `success` and `data` envelope with optional `meta`, and error responses use a `success` and `error` envelope with a stable error code mapped to an HTTP status.
- Mutating endpoints validate input at the boundary and return appropriate success or error status codes.
- Authentication uses the `Authorization: Bearer <token>` header.
- Authorization failures return `401` for missing or invalid authentication and `403` for insufficient permissions.
- Collection endpoints support pagination, filtering, and sorting using documented query parameters.
- The complete contract is documented in OpenAPI during Phase 27.

## Frontend Architecture Baseline

The customer application and admin dashboard are independent React, TypeScript, and Vite applications styled with Tailwind CSS. Each application owns its routing, state management, API client, and presentation components.

- TypeScript runs in strict mode.
- Components are function components with hooks and clear separation between presentation, data access, and state.
- Server state is owned by the backend; frontend stores do not become a second source of truth.
- The API client centralizes base URL configuration, authentication headers, error normalization, and token refresh behavior.
- The customer application is mobile-first and verified on Android viewport sizes. The admin dashboard is designed for desktop workflows.
- The customer application foundation from Phase 15 provides strict TypeScript, Vite build tooling, Tailwind CSS, React Router, a centralized typed API client with envelope and error handling, and Vitest coverage.
- The customer authentication interface from Phase 16 provides registration and login pages, a persisted session store, automatic access-token refresh through the centralized API client, authentication context, protected routes with return paths, and sign-out that revokes the refresh token.
- The customer product interface from Phase 17 provides catalog homepage discovery, a URL-synchronized product listing with search, category, price, sorting, and pagination controls, product detail pages with image galleries, and explicit loading, empty, error, retry, and not-found states.
- The customer shopping interface from Phase 18 adds a server-synchronized cart context, product add-to-cart controls, a cart page with quantity and removal controls, a checkout page with saved address selection and inline address creation, and an order confirmation page backed by the cart, user address, and order APIs.
- The customer account interface from Phase 19 adds a profile editor synchronized with the session store, address management with create, edit, default selection, and deletion, a URL-synchronized order history with status filtering, sorting, and pagination, and order detail pages with tracking stages and pending-order cancellation.
- The admin dashboard foundation from Phase 20 provides a strict TypeScript and Vite application with Tailwind CSS, React Router, a centralized typed API client with automatic token refresh, admin-only authentication verified through `/api/v1/auth/login` and `/api/v1/admin/access`, protected routes with return paths, permission-aware navigation and module guards, and a desktop-oriented shell with backend health and module entry points.
- The admin inventory interface from Phase 22 adds a URL-synchronized stock overview with product lookup, low-stock indicators, filtering, sorting, and pagination, plus product inventory detail pages with threshold updates, signed stock adjustments, conflict handling, and paginated adjustment history.
- The admin order interface from Phase 23 adds a URL-synchronized order overview with status and customer filters, sorting, and pagination, plus order detail pages with item and address summaries, fulfillment status transitions, confirmation-protected cancellation, and permission-gated payment verification.
- The admin customer interface from Phase 24 adds a URL-synchronized customer overview with name and email search, role and account status filters, sorting, and pagination, plus customer detail pages with account metadata and editing for profile fields, roles, and account status with self-protection for the signed-in administrator.
- The analytics interface from Phase 25 adds a permission-protected backend report aggregating sales, revenue and payment statuses, order statuses, top product performance, and inventory health, plus an admin dashboard at `/analytics` with refresh, loading, error, retry, empty, and permission-aware states.
- The customer application becomes an installable PWA in Phase 26.

## Deployment Topology

Containerization in Phase 30 packages the backend, customer frontend, admin frontend, MySQL, Redis, and Nginx as separate services orchestrated with Docker Compose. Nginx terminates client traffic, serves frontend assets, and proxies API requests to the backend. MySQL and Redis remain on the internal network without public exposure. Health checks verify service readiness before dependent services start.

GitHub Actions in Phase 31 automates backend builds, frontend builds, lint checks, tests, and delivery workflows. Secrets are injected from GitHub encrypted secrets or the deployment environment and are never stored in the repository.

## Architectural Principles

- Prefer a modular monolith over premature distributed complexity.
- Make module boundaries explicit and dependencies directional.
- Enforce data integrity in the database as well as the application.
- Keep business rules out of controllers, frontend components, and SQL scripts.
- Treat security, validation, and transactions as first-class design concerns.
- Surface failures explicitly with typed errors and meaningful status codes.
- Rely on descriptive naming and clear functions instead of source comments.
- Ship automated tests with each feature.

## Phase Alignment

- Phases 02 to 04 establish the backend foundation, architecture, and database infrastructure.
- Phases 05 to 08 deliver identity, authorization, and user management.
- Phases 09 to 14 deliver catalog, inventory, cart, orders, and payments.
- Phases 15 to 19 deliver the customer application.
- Phases 20 to 24 deliver the admin dashboard.
- Phase 25 adds analytics, and Phase 26 matures the customer application into a PWA.
- Phases 27 to 29 deliver API documentation, automated testing, and security hardening.
- Phases 30 to 32 deliver containerization, CI/CD, and release finalization.
