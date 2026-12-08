# Fixora — Premium Platform Architecture

## Product direction
- Visual style: premium, calm, confident, high-trust.
- Languages: English and Bangla (user-selectable).
- Delivery: web customer experience and Qt/QML Android application in parallel.
- Existing backend: C++20 + Drogon.
- Existing database: PostgreSQL 18 (`fixora_db`).
- Preserve the current working `/api/health`, `/api/db-test`, and booking insert flow. Do not replace or drop existing tables.

## User roles
1. Customer: signup/login, manage profile, search services, create requests, compare quotations, book, track, pay, review and complain.
2. Service provider/technician: onboarding, profile, service area, availability, receive requests, quote, accept assigned work, update progress.
3. Administrator: verify providers, manage users/services, monitor requests/bookings/payments, resolve complaints and view reports.

## Core customer journey
Register/login → browse/search service → submit request (problem, location, preferred date) → provider quotations → customer compares/accepts → confirmed booking → payment record/gateway → timestamped service progress → completion → review.

## Architecture layers
### Presentation
- `website/`: responsive HTML/CSS/JS customer-facing web app.
- `mobile_qt/`: Qt 6/QML Android app; share API contracts and translation keys with web.
- Admin dashboard: separate protected route/application shell; do not expose admin actions in customer UI.

### API / application layer (Drogon)
- AuthController: customer/provider login, registration, logout, session validation.
- ServiceController: categories, services, search and filters.
- ProviderController: provider directory, profile, availability, provider onboarding.
- RequestController: customer service requests and provider quotation workflow.
- BookingController: booking creation, assignment, cancellation and status.
- TrackingController: append-only progress events and customer-visible timeline.
- PaymentController: payment intents/records, gateway callbacks and verification.
- ReviewController, ComplaintController, NotificationController, AdminController.
- Middleware: authentication, role authorization, input validation, request IDs and rate limiting.

### Data layer (PostgreSQL)
Retain existing `customers`, `technicians`, `services`, `bookings`, `payments`, and `customer_sessions` tables. Add new tables through versioned, additive migrations only after checking current columns and constraints:
- `providers` / `provider_services` / `provider_availability`
- `service_requests`
- `quotations`
- `booking_status_history`
- `payment_attempts` (separate from existing payment records)
- `reviews`, `complaints`, `notifications`
- `admin_users` or a unified `users` model after an explicit migration design decision.

Do not assume a provider is the same entity as a technician until the current schema and business rules are reviewed. Avoid storing raw passwords or payment-card data. Store password hashes and hashed session tokens; never log secrets.

## Existing design-pattern mapping
- BookingFacade: orchestrates booking use cases.
- BookingBuilder: validates/builds booking request objects.
- ServiceHandlerFactory: resolves service-specific handlers.
- TechnicianAssignmentStrategy: nearest/highest-rated/lowest-workload strategy, applied only to eligible and available technicians.
- ServiceCost Decorator: adds emergency/parts/warranty charges.
- BookingServiceProxy: authorization and validation boundary.
- PostgreSQL Repository: persistence abstraction.
- BookingEventPublisher / Observer: booking and progress notifications.
- Payment Adapter: gateway-specific adapters; sandbox first.
- Logger Singleton: structured application logging.

## API conventions
- Base URL for local development: `http://localhost:8080`.
- JSON request/response; UTF-8; dates as ISO `YYYY-MM-DD`; timestamps as ISO 8601 with timezone.
- Use HTTP status codes consistently; validate ownership on every customer booking/tracking/payment read.
- Authentication: secure random opaque session token in an HttpOnly, Secure, SameSite cookie for browser sessions where possible. Store only SHA-256 token hash server-side. For Android, use secure OS storage. Never place passwords or raw long-lived tokens in URLs.
- All payment callbacks must be verified server-to-server; a client success screen is not proof of payment.

## Development sequence
1. Keep current Drogon server and PostgreSQL baseline working.
2. Finish auth API and role/session middleware.
3. Implement public service search and provider availability.
4. Implement customer service request and provider quotations.
5. Implement customer-selected provider and booking lifecycle.
6. Implement tracking history and customer dashboard.
7. Integrate payment sandbox and callback verification.
8. Build provider and admin dashboards.
9. Connect Qt/QML Android client to the same API.
10. Add tests, deployment configuration, backups, security review and demo data.

## Honest implementation status
The included website is a polished responsive frontend prototype. Signup/login, live service search, provider results, booking submission, tracking and payment are UI/API integration points, not yet live backend features. Existing backend health/database/booking tests remain separate and should continue to pass.
