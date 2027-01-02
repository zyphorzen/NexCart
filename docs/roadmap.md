# NexCart Roadmap

## Delivery Model

NexCart is built through 32 sequential phases. Each phase represents one independently deliverable feature or foundation unit and follows the lifecycle defined in [Development Conventions](development-conventions.md): inspect, plan, implement, validate, commit, push, and report.

Execution rules:

- Phases are executed in the order listed below.
- A phase begins only after the previous phase is complete, committed, pushed, verified, and approved.
- One phase is implemented per instruction, with no automatic continuation.
- Each completed phase stops with a completion report and waits for the instruction `Lanjut phase berikutnya.`

## Phases

| Phase | Feature                      | Scope                                                                                                                                                        | Commit Message                                      |
| ----- | ---------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------------- |
| 01    | Repository Foundation        | Initialize Git, directory structure, README, Git ignore rules, initial conventions, and project documentation                                                | `feat: initialize nexcart repository`               |
| 02    | C++ Backend Foundation       | Configure CMake and C++23, integrate Drogon, create the backend entry point, configure build targets, verify startup                                         | `feat: initialize cpp backend foundation`           |
| 03    | Backend Architecture         | Modular layers, module boundaries, configuration management, centralized error handling, and API response conventions                                        | `feat: establish modular backend architecture`      |
| 04    | Database Foundation          | MySQL connection, database configuration, migration structure, database health checks, and connectivity verification                                         | `feat: establish mysql database infrastructure`     |
| 05    | User Database                | Users, roles, and addresses tables with foreign keys, indexes, and initial migrations                                                                        | `feat: implement user database schema`              |
| 06    | Authentication               | Registration, login, password hashing, JWT access tokens, refresh token management, logout, and authentication middleware                                    | `feat: implement authentication system`             |
| 07    | Authorization                | Role-based access control, admin and customer permissions, protected endpoints, and authorization tests                                                      | `feat: implement role based authorization`          |
| 08    | User Management              | User profile, profile updates, address CRUD, and admin user management                                                                                       | `feat: implement user management`                   |
| 09    | Product Categories           | Category schema, CRUD, validation, and endpoints                                                                                                             | `feat: implement product category management`       |
| 10    | Product Catalog              | Product schema, CRUD, details, images, search, filtering, sorting, and pagination                                                                            | `feat: implement product catalog`                   |
| 11    | Inventory Management         | Inventory schema, stock tracking, adjustments, validation, transaction-safe updates, and concurrent purchase protection                                      | `feat: implement inventory management`              |
| 12    | Shopping Cart                | Cart schema, cart creation, add product, update quantity, remove product, subtotal calculation, and availability validation                                  | `feat: implement shopping cart`                     |
| 13    | Order Management             | Order and order item schema, order creation, statuses, history, cancellation, and checkout transaction                                                       | `feat: implement order management`                  |
| 14    | Payment Foundation           | Payment schema, payment records, statuses, provider abstraction, mock provider, idempotency, and verification                                                | `feat: implement payment processing`                |
| 15    | Customer Frontend Foundation | React, TypeScript, Vite, Tailwind CSS, frontend architecture, and API client                                                                                 | `feat: initialize customer frontend`                |
| 16    | Customer Authentication UI   | Registration page, login page, authentication state, protected routes, and token management                                                                  | `feat: implement customer authentication interface` |
| 17    | Customer Product Interface   | Homepage, product listing, product detail, search, filtering, and responsive layout                                                                          | `feat: implement customer product interface`        |
| 18    | Customer Shopping Interface  | Cart UI, quantity controls, checkout UI, address selection, and order confirmation                                                                           | `feat: implement customer shopping interface`       |
| 19    | Customer Account             | Profile page, address management, order history, order details, and order tracking interface                                                                 | `feat: implement customer account interface`        |
| 20    | Admin Frontend Foundation    | Admin application initialization, layout, routing, API client, and admin authentication                                                                      | `feat: initialize admin dashboard`                  |
| 21    | Admin Product Management     | Product listing, creation, editing, deletion, category management, and product image management                                                              | `feat: implement admin product management`          |
| 22    | Admin Inventory Management   | Inventory overview, stock adjustments, stock history, and low-stock indicators                                                                               | `feat: implement admin inventory dashboard`         |
| 23    | Admin Order Management       | Order listing, order details, status updates, payment verification, and cancellation management                                                              | `feat: implement admin order management`            |
| 24    | Admin Customer Management    | Customer listing, customer details, customer search, and account management                                                                                  | `feat: implement admin customer management`         |
| 25    | Analytics                    | Sales overview, revenue statistics, order statistics, product performance, and inventory statistics                                                          | `feat: implement ecommerce analytics dashboard`     |
| 26    | Progressive Web App          | Web manifest, service worker, installability, offline fallback, cache strategies, and Android responsive verification                                        | `feat: implement customer progressive web app`      |
| 27    | API Documentation            | OpenAPI specification, endpoint documentation, request and response schemas, authentication documentation, and error documentation                           | `docs: document nexcart rest api`                   |
| 28    | Automated Testing            | Backend unit tests, service tests, repository tests, API integration tests, authentication tests, frontend tests, and regression testing                     | `test: implement automated application testing`     |
| 29    | Security Hardening           | Input validation, SQL injection prevention, authorization verification, rate limiting, secure headers, CORS, secret management, and dependency audit         | `feat: implement application security hardening`    |
| 30    | Containerization             | Backend Dockerfile, frontend Dockerfiles, MySQL and Redis services, Docker Compose, Nginx reverse proxy, and health checks                                   | `build: containerize nexcart services`              |
| 31    | CI/CD                        | GitHub Actions for C++ build, frontend builds, testing, linting, and deployment workflow                                                                     | `ci: implement github actions pipeline`             |
| 32    | Final Quality Assurance      | Full build, full automated tests, API verification, migration verification, security review, performance review, documentation review, and Git history audit | `chore: finalize nexcart release`                   |

## Status

| Phase    | Status   |
| -------- | -------- |
| 01       | Complete |
| 02       | Complete |
| 03       | Complete |
| 04       | Complete |
| 05       | Complete |
| 06       | Complete |
| 07       | Complete |
| 08       | Complete |
| 09       | Complete |
| 10       | Complete |
| 11       | Complete |
| 12       | Complete |
| 13       | Complete |
| 14       | Complete |
| 15       | Complete |
| 16       | Complete |
| 17       | Complete |
| 18       | Complete |
| 19       | Complete |
| 20       | Complete |
| 21       | Complete |
| 22       | Complete |
| 23       | Complete |
| 24       | Complete |
| 25       | Complete |
| 26 to 32 | Planned  |
