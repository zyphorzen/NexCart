# NexCart

NexCart is an omnichannel e-commerce platform for discovering, purchasing, and managing products across customer and administrative experiences. It is organized as a modular monolith with a modern C++ backend, relational MySQL storage, Redis-backed supporting services, and dedicated React applications for customers and administrators.

## Current Status

Phase 03 — Backend Architecture is complete. The backend now has documented layer and module boundaries, typed environment configuration with startup validation, a shared error model mapped to HTTP statuses, consistent success and error API envelopes, and centralized Drogon error and exception handlers. GoogleTest unit tests and smoke tests cover configuration, response construction, startup, and framework error handling. Database infrastructure begins in Phase 04.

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
│   ├── development-conventions.md
│   └── roadmap.md
├── frontend/
│   ├── admin/
│   └── customer/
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
NEXCART_HOST=0.0.0.0 NEXCART_PORT=8080 NEXCART_THREADS=0 ./build/bin/nexcart_backend
```

Alternatively, run `make run PORT=8080`. Configuration is loaded from the environment at startup and invalid values stop the process before it binds a socket.

| Variable          | Default   | Valid Values                                                       |
| ----------------- | --------- | ------------------------------------------------------------------ |
| `NEXCART_HOST`    | `0.0.0.0` | Non-empty host without whitespace                                  |
| `NEXCART_PORT`    | `8080`    | Integer from `1` to `65535`                                        |
| `NEXCART_THREADS` | `0`       | Integer from `0` to `1024`; `0` lets Drogon use the CPU core count |

Empty values are treated as unset and use defaults. Application routes are introduced in subsequent phases; until then, unmatched requests receive the standard JSON `not_found` error envelope documented in [API Conventions](docs/api-conventions.md).

MySQL 8 infrastructure is introduced in Phase 04, frontend tooling in Phase 15 and Phase 20, and containerized orchestration in Phase 30.
