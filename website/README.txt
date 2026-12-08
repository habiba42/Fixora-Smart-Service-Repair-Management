FIXORA WEBSITE UPDATE

Replace these three files in your existing project:
  Fixora/website/app.js
  Fixora/website/index.html
  Fixora/website/styles.css

Keep your existing C++ Drogon backend and PostgreSQL files unchanged.

LOCAL TESTING
1. Start the Drogon backend from Fixora/backend.
2. Open Fixora/website/index.html using VS Code Live Server (recommended).
3. Test signup/login, service search, date selection, technician selection, booking, and My bookings.

API ROUTES USED
- POST /api/auth/signup
- POST /api/auth/login
- GET  /api/auth/me
- POST /api/auth/logout
- GET  /api/services
- GET  /api/technicians?date=YYYY-MM-DD
- POST /api/bookings
- GET  /api/bookings

Payment status is shown in booking history. This update does not claim to implement a live payment gateway.
