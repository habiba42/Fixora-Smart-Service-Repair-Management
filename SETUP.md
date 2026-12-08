# Fixora — Website + Drogon/PostgreSQL integration (Milestone 1)

This update connects the existing premium bilingual website to the existing Drogon API and PostgreSQL database.

## Included files

- `backend/main.cpp` — signup, login, logout, session validation, service search, available technicians, customer-selected booking, customer booking history, and safe pending-payment recording.
- `website/app.js` — calls the API, manages the login session, searches services, loads technicians, creates bookings, and displays the customer's booking history.
- `website/index.html` — adds the customer dashboard and booking dialog while retaining the existing page layout.
- `website/styles.css` — styles the new UI in the existing premium design.
- `database/fixora_auth_migration.sql` — database setup/migration.

## Important safety notes

- Back up your current files before replacing them.
- Do not overwrite `backend/config.json`. It contains your local database settings.
- The old customer row can be claimed during signup if its email already exists and its `password_hash` is still NULL. This preserves its existing bookings.
- Passwords are hashed with PBKDF2-HMAC-SHA256 (210,000 iterations). Raw passwords are never stored.
- The browser receives a random session token. PostgreSQL stores only the SHA-256 hash of that token.
- The payment endpoint now creates a `Pending` record only. It does NOT charge money or claim that a gateway payment succeeded. A real payment gateway must be integrated and verified separately.
- This is a local development milestone. Before public deployment, restrict CORS to your real website domain, add HTTPS, rate limiting, email verification, and production security review.

## Step 1 — Back up and copy the files

Copy the files from this package into your existing project:

- `backend/main.cpp` → `Fixora/backend/main.cpp`
- `website/app.js` → `Fixora/website/app.js`
- `website/index.html` → `Fixora/website/index.html`
- `website/styles.css` → `Fixora/website/styles.css`

Do not delete your `include` folder, `src` folder, `mobile_qt` folder, or `backend/config.json`.

## Step 2 — Run the database migration

Open PostgreSQL/pgAdmin Query Tool for `fixora_db`, or open psql and run:

```sql
\c fixora_db
```

Then execute the complete contents of `database/fixora_auth_migration.sql`.

The migration adds the authentication columns/table if needed and adds a database rule preventing the same technician from receiving two non-cancelled bookings on the same date.

If the unique booking index reports duplicate rows, run the duplicate-check query shown in the SQL file and resolve those rows before creating the index.

## Step 3 — Link OpenSSL in CMake

The new backend uses OpenSSL for secure password hashing, random session tokens, and token hashing.

Open `Fixora/backend/CMakeLists.txt`.

Add this line after `find_package(Drogon CONFIG REQUIRED)`:

```cmake
find_package(OpenSSL REQUIRED)
```

Find your existing `target_link_libraries` line and add `OpenSSL::Crypto` to it. For example:

```cmake
target_link_libraries(fixora_backend PRIVATE Drogon::Drogon OpenSSL::Crypto)
```

Keep any other libraries already listed on that line.

## Step 4 — Rebuild the backend

Use the MSYS2 UCRT64 terminal (the one where `drogon_ctl version` worked).

First stop only the old `fixora_backend.exe` server by pressing `Ctrl+C` in its terminal. Do NOT stop the Windows service `postgresql-x64-18`.

Then run:

```bash
cd ~/Fixora/backend
cmake -S . -B build -G Ninja -DDrogon_DIR=/ucrt64/lib/cmake/Drogon-shared -DTrantor_DIR=/ucrt64/lib/cmake/Trantor-shared
cmake --build build
```

If the build succeeds, start the backend from the `backend` directory:

```bash
./build/fixora_backend.exe
```

Keep this terminal open while testing the website. The existing `config.json` must still point to PostgreSQL database `fixora_db` and the API listener should use port `8080`.

## Step 5 — Open the website

Open `Fixora/website/index.html` with VS Code Live Server, or open the file in Chrome.

The frontend calls:

```text
http://localhost:8080
```

If you change the backend port, update `API_BASE` near the top of `website/app.js`.

## Step 6 — Test in this order

1. Open `http://localhost:8080/api/health` — expect `status: success`.
2. Open `http://localhost:8080/api/services` — expect the service list from PostgreSQL.
3. In the website, click **Get started**, create an account, and use an email address. If you use the old `habiba@gmail.com` customer row whose password hash is NULL, signup will set a password on that existing customer row and keep its bookings.
4. Log out and log in again.
5. Search for `Electrical Repair` or `Plumbing`.
6. Choose **Book this service**, select a future date, select a technician, enter the problem and address, then confirm.
7. Open **My bookings** to see the booking ID, service, technician, date, status, and payment status.
8. In psql, verify:

```sql
SELECT b.booking_id, c.name, s.service_name, t.name AS technician,
       b.booking_date, b.status
FROM bookings b
JOIN customers c ON c.customer_id = b.customer_id
JOIN services s ON s.service_id = b.service_id
JOIN technicians t ON t.technician_id = b.technician_id
ORDER BY b.booking_id;
```

## Current milestone boundaries

Included now: customer signup/login, session validation/logout, service search, technician availability by date, customer-selected technician booking, and customer-only booking history. Your current sample database contains AC Repair, Electrical Repair, and Plumbing; the Automobile tile will show no result until an Automobile service is added to the `services` table.

Not yet included: technician/provider login portal, admin dashboard, live technician GPS tracking, booking status update controls, online payment gateway, notifications, password reset, and the Qt mobile app API screens. These are separate milestones; do not represent them as completed yet.
