# NexCart

NexCart is an omnichannel e-commerce platform for discovering, purchasing, and managing products across customer and administrative experiences. It is organized as a modular monolith with a modern C++ backend, relational MySQL storage, Redis-backed supporting services, and dedicated React applications for customers and administrators.

## Current Status

Phase 01 — Repository Foundation is complete. The repository contains the project documentation, development conventions, and top-level directory structure. Application implementation begins with the backend foundation in Phase 02.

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
├── .editorconfig
├── .gitattributes
├── .gitignore
├── README.md
├── backend/
│   ├── config/
│   ├── include/nexcart/
│   ├── migrations/
│   ├── src/
│   └── tests/
├── docs/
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

- [Architecture](docs/architecture.md) describes system boundaries, planned layers, data ownership, and deployment topology.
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

Prerequisites and local setup commands are introduced as the corresponding components are implemented. The backend toolchain is configured in Phase 02, database infrastructure in Phase 04, frontend tooling in Phase 15 and Phase 20, and containerized local orchestration in Phase 30.
