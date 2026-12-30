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

The backend follows a modular, layered architecture within a single deployable service.

### Layers

- Presentation layer: Drogon controllers, route registration, request decoding, response encoding, authentication middleware, and input validation at the HTTP boundary.
- Application layer: use-case services that orchestrate workflows, enforce authorization, manage transaction boundaries, and coordinate domain objects and infrastructure interfaces.
- Domain layer: entities, value objects, business rules, repository interfaces, and provider abstractions. Domain code does not depend on Drogon, MySQL, or Redis.
- Infrastructure layer: Drogon ORM repositories, MySQL access, Redis integration, JWT and password hashing implementations, payment provider adapters, configuration loading, and logging.

Dependencies point inward. Presentation depends on application and domain contracts. Application depends on domain contracts. Infrastructure implements contracts defined by the application and domain layers. Domain code has no outward dependencies.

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

Each module owns its data and exposes behavior through application services. Modules coordinate through explicit service interfaces instead of reaching into each other's repositories or tables. Cross-module workflows, such as checkout, are owned by the application layer and executed inside a single database transaction when consistency requires it.

### Cross-Cutting Concerns

- Configuration is supplied through environment variables, validated during startup, and never committed with secrets.
- Errors are handled centrally and translated into consistent API responses with appropriate HTTP status codes.
- Authentication uses signed JWT access tokens and managed refresh tokens.
- Authorization is enforced in the application layer rather than only at routes.
- Logging is structured and never records passwords, tokens, or other sensitive values.
- Database access is parameterized through the ORM or prepared statements.

## Data Architecture

MySQL 8 is the transactional system of record. The schema is normalized, uses primary keys, foreign keys, unique constraints, check constraints where appropriate, and indexes aligned with query patterns. Schema changes are applied through ordered, reproducible migrations.

Key data rules:

- Monetary values use fixed-precision decimal columns rather than floating-point types.
- Stock changes execute inside transactions with row-level locking to prevent overselling under concurrency.
- Order records preserve the price and product information required for historical accuracy.
- Payment operations are idempotent and reconciled against recorded payment state.
- Timestamps are stored in UTC.
- Referential integrity is enforced by the database in addition to application validation.

Redis provides ephemeral and supporting capabilities such as caching, token-related state, and rate-limit counters. Redis is never the authoritative source for users, catalog, inventory, orders, or payments. Any Redis-backed feature must degrade safely or fail explicitly when Redis is unavailable.

## API Design Baseline

The API is RESTful and exchanges JSON. Versioned routes are grouped under `/api/v1`. Collection resources use plural nouns, and state changes use explicit action sub-resources when a state transition cannot be represented cleanly by standard HTTP methods.

- Requests and responses use consistent envelopes defined in Phase 03.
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
