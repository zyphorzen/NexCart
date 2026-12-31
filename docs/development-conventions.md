# Development Conventions

## Scope

These conventions apply to every phase and every file in the NexCart repository. A change is not ready to commit until it satisfies the relevant rules in this document.

## No Comment Policy

Source code, SQL, and configuration files contain no comments. This rule is absolute and applies to:

- C++, TypeScript, JavaScript, SQL, and shell scripts.
- CMake, JSON, YAML, Dockerfiles, Nginx configuration, and environment templates.
- `.gitignore`, `.editorconfig`, `.gitattributes`, and other repository configuration files.

Prohibited content includes single-line comments, multi-line comments, inline comments, `TODO` and `FIXME` markers, explanatory notes inside source files, and commented-out code. Markdown documentation may explain architecture, behavior, and usage because it is not executable source or configuration.

Self-documenting code is achieved through descriptive names, small focused functions, explicit types, strong domain modeling, and clear module boundaries. If code needs a comment to be understood, the code should be restructured or renamed.

## Backend Conventions

- Language standard: C++23, built with CMake.
- Framework: Drogon with Drogon ORM.
- Namespace: `nexcart`, with sub-namespaces matching module boundaries.
- Public headers: `backend/include/nexcart/<layer>` where layers are `domain`, `application`, `infrastructure`, and `http`, alongside shared `core`, `config`, and `http` foundations.
- Implementations: `backend/src/<layer>` mirroring the public header structure.
- Composition root: `backend/src/main.cpp`; it wires dependencies and contains no business rules.
- Tests: `backend/tests`, with GoogleTest unit tests under `backend/tests/unit`.
- Database migrations: `backend/migrations`.
- Configuration templates: `backend/config`.

Code expectations:

- Follow RAII and express ownership through smart pointers, values, and references. Avoid raw owning pointers and manual memory management.
- Apply `const` correctness and accept read-only text as `std::string_view` where lifetime permits.
- Use `std::optional` for values that may be absent and `std::expected` when available in the selected standard library for recoverable operations.
- Use move semantics for transfer of ownership and avoid unnecessary copies.
- Keep domain code independent of Drogon and database types. Application code depends on domain contracts and shared `core` types, not on Drogon controllers, ORM models, or infrastructure headers.
- Keep module boundaries explicit. Modules do not include another module's infrastructure headers, reach into another module's repositories, or write directly to another module's tables.
- Read configuration only through the `config` module. Code outside `config` does not call `std::getenv` directly.
- Validate inputs at the HTTP boundary and enforce invariants in the domain and application layers.
- Signal expected failures with `nexcart::core::AppError` and a stable `ErrorCode`; controllers and services do not hand-build error envelopes.
- Handle errors explicitly. Do not swallow failures or return ambiguous success values.
- Mark overrides and useful compile-time checks, and enable strict compiler warnings for project targets.
- Format C++ sources with `clang-format` using the repository `.clang-format`. Modified C++ files must pass `clang-format --dry-run --Werror`.

Compiler warnings are treated as errors by default for backend targets. Linting and static analysis tooling are configured in the phase that introduces the corresponding component and must pass before commits in that component.

## Database Conventions

- Engine: MySQL 8 with InnoDB and UTF-8 character encoding.
- Table names use plural snake_case, for example `users`, `roles`, and `addresses`.
- Column names use snake_case.
- Primary keys use `id`. Foreign keys use `<singular_entity>_id`, for example `user_id`.
- Timestamps use `created_at` and `updated_at` and are stored in UTC.
- Constraint names use `fk_`, `uq_`, `idx_`, and `chk_` prefixes followed by descriptive names.
- Foreign keys, unique constraints, nullability, and check constraints express invariants in the schema.
- Indexes are added for foreign keys and documented query patterns rather than by default on every column.
- Migrations are ordered, reproducible, and applied forward through `nexcart_migrate`, which records each applied version and SHA-256 checksum in `schema_migrations`. Applied migrations are never edited; corrections are introduced through new migrations.
- Multi-step writes that must remain consistent execute inside transactions with appropriate isolation and locking.
- Monetary values use fixed-precision `DECIMAL` columns.

## Frontend Conventions

- React with TypeScript in strict mode, built with Vite and styled with Tailwind CSS.
- Customer and admin applications live in `frontend/customer` and `frontend/admin` respectively.
- Components are function components. Shared behavior is expressed through hooks and focused modules.
- Keep data fetching, state management, and presentation separated. Server state remains authoritative on the backend.
- API calls go through each application's centralized API client. Components do not construct raw URLs or manage authentication headers directly.
- Handle loading, empty, error, and success states explicitly.
- Avoid `any`; model API payloads with explicit types that match the documented API contract.
- Accessibility is required: semantic elements, keyboard navigation, visible focus states, labels for inputs, and sufficient color contrast.
- The customer interface is mobile-first and verified at Android viewport sizes. The admin interface targets desktop workflows and remains usable on smaller screens.

Customer frontend tooling (Vite, TypeScript, ESLint, Tailwind CSS, and Vitest) is configured in Phase 15, and admin dashboard tooling is configured in Phase 20.

## API Conventions

- RESTful JSON over HTTPS, versioned under `/api/v1`.
- Resource paths use plural nouns. Nested resources are used only for genuine ownership relationships.
- Use standard HTTP methods and meaningful status codes: `200`, `201`, `204`, `400`, `401`, `403`, `404`, `405`, `409`, `422`, `429`, `500`, and `503` as appropriate.
- Responses follow the envelopes and error mappings defined in [API Conventions](api-conventions.md). Success bodies use `success` and `data` with optional `meta`; error bodies use `success` and `error` with a stable machine-readable code, a human-readable message, and optional field-level details.
- Use the shared response builders in the HTTP layer instead of constructing JSON envelopes directly in controllers or application code.
- Validate request payloads and query parameters at the boundary before invoking application services.
- Authenticated routes use bearer access tokens. Authorization is enforced by application services in addition to route middleware.
- Never return stack traces, database errors, secrets, or internal identifiers that are not part of the contract.
- Collection endpoints provide pagination metadata, filtering, and sorting according to the OpenAPI contract.

## Configuration and Secrets

- Runtime configuration is supplied through environment variables with documented defaults where safe. Backend variables use the `NEXCART_` prefix.
- Backend configuration is loaded by the `config` module into typed values and returned as `std::expected<AppConfig, ConfigError>`. Invalid values stop startup before the server binds a listener.
- Environment files are named `.env` or `.env.<environment>`. They are ignored by Git. Only `.env.example` files containing placeholder values are committed.
- Secrets, tokens, private keys, certificates, and real credentials are never committed, logged, or embedded in frontend bundles.
- Configuration is validated at startup and the process fails fast when required values are missing or invalid.
- Tests use isolated test configuration and never depend on production credentials or ambient environment variables.

## Git Workflow

- The primary branch is `main`.
- Each phase produces one feature commit whenever practical. Unrelated changes are never mixed into a feature commit.
- Commit messages follow Conventional Commits without scopes: `<type>: <description>`.
- Allowed types are `feat` for features, `fix` for bug fixes, `refactor` for refactoring, `test` for tests, `docs` for documentation, `build` for build and packaging changes, `ci` for pipeline changes, and `chore` for maintenance.
- The description is concise, lowercase, and imperative, for example `feat: initialize nexcart repository`.
- Never force push. Never amend commits that have already been pushed.
- Never commit secrets, credentials, generated build outputs, dependencies, editor state, or operating system files.
- Commits are created only when the build succeeds, relevant tests pass, no prohibited comments exist, and the diff contains only files belonging to the current phase.

## Phase Lifecycle

Every phase follows seven steps:

1. Inspect the repository, branch, Git status, previous implementation, and dependencies.
2. Plan the feature scope, affected modules, expected behavior, edge cases, and test cases.
3. Implement only the current feature with modular, maintainable code.
4. Validate formatting, linting, builds, unit tests, integration tests where applicable, regression behavior, comment policy, and the Git diff.
5. Commit using the required Conventional Commit message.
6. Push to the configured GitHub remote and verify the remote branch and push result.
7. Report completion and stop until the next phase is explicitly approved.

The next phase begins only after the instruction `Lanjut phase berikutnya.` is provided.

## Validation Gates

Before every commit, confirm all of the following:

- Formatting has been applied to modified source files.
- Lint checks pass where tooling is configured.
- Affected components build successfully.
- Unit tests pass, and integration or API tests pass when the phase affects those paths.
- No regressions were introduced in existing functionality.
- Modified source, SQL, and configuration files contain no prohibited comments.
- The staged diff contains only files belonging to the current phase.
- No secrets, credentials, build artifacts, or dependency directories are staged.

## Testing Conventions

- Backend unit tests use GoogleTest, live under `backend/tests/unit`, and are registered with CTest. Behavioral smoke tests live under `backend/tests` and execute the built backend binary. Database-backed verification runs against MySQL 8 using the configured `NEXCART_DB_*` variables.
- Service and repository tests cover business rules, transaction behavior, and data access against realistic database instances where practical.
- API integration tests exercise complete HTTP flows including authentication, authorization, validation, and error responses.
- Frontend tests cover user-visible behavior, form validation, authentication state, cart and checkout flows, and critical admin operations.
- Each feature adds tests for its new behavior and regression coverage for fixed defects. Phase 28 consolidates and expands the automated suite across the full application.
- Tests are deterministic, isolated, and independent of execution order. Tests never depend on real customer data or committed secrets.
- Test names describe the behavior under test rather than implementation details.

## Documentation Conventions

- Documentation uses Markdown and is stored in `docs`, except the root `README.md`.
- `README.md` provides the project overview, current status, layout, and entry points to deeper documentation.
- `docs/architecture.md` describes structure, boundaries, and design decisions.
- `docs/api-conventions.md` defines API envelopes, error codes, status mappings, and error handling rules.
- `docs/development-conventions.md` defines working standards.
- `docs/roadmap.md` tracks delivery phases.
- API documentation is authored as an OpenAPI specification in Phase 27 and must match implemented behavior.
- Documentation is updated in the same commit as behavior it describes. Broken links and stale instructions are defects.
