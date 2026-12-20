FIXORA ADMIN PORTAL - FRONTEND ADDITION

This folder contains a separate admin login and overview dashboard.
It does not replace or modify the existing customer website.

INSTALL
1. Copy the complete "admin" folder into your existing Fixora/website/ folder.
2. Keep your existing website/index.html, app.js and styles.css unchanged.
3. Ensure the Drogon backend is running at http://localhost:8080.
4. Serve the website folder using your existing local web server.
5. Open /admin/ (or /admin/index.html).

WORKING FEATURES
- Admin login: POST /api/admin/login
- Session verification: GET /api/admin/me
- Admin logout: POST /api/admin/logout
- Dashboard statistics: GET /api/admin/dashboard
- Statistics are fetched from the backend; no sample values are embedded.
- Admin session token is stored in sessionStorage, separate from customer sessions.

IMPORTANT
- This is a frontend addition, not a full production deployment.
- Bookings, customers, technicians, services and payments management screens are not implemented yet; their navigation deliberately says they are next modules instead of showing fake records.
- Before deployment, use HTTPS, restrict CORS to the real website origin, protect cookies/tokens appropriately, add rate limiting and verify all admin routes server-side.
- Do not put database credentials in website files.
