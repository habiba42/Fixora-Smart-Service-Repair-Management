FIXORA BOOKING MANAGEMENT UPDATE
================================

This update adds a real Admin Booking Management page and the protected Drogon API
routes it uses. It is designed for the Fixora source version shared in the
December 17, 2026 conversation.

PACKAGE CONTENTS
----------------
website/admin/dashboard.html   Updated Overview navigation
website/admin/bookings.html    New Booking Management page
website/admin/bookings.js      Loads real bookings, searches, filters, manages records
website/admin/admin.css        Booking page styles appended to existing styles
backend/main.cpp               Full main.cpp with three new protected admin routes

INSTALL
-------
1. BACK UP your current Fixora project before copying anything.
2. Extract this ZIP into your Fixora project root, preserving the website/ and
   backend/ folders. Allow overwrite for the listed files.
3. The backend/main.cpp in this package is based on the full main.cpp source
   shared in the conversation. If you have made newer changes locally since
   sharing that source, compare/merge the three ADMIN BOOKING route blocks and
   CORS route entries rather than replacing newer work.
4. Keep backend/include/adminAuth.h and backend/config.json unchanged.
5. In the MSYS2 terminal:
       cd ~/Fixora/backend
       taskkill //F //IM fixora_backend.exe
       cmake --build build
       ./build/fixora_backend.exe
   If taskkill reports no matching process, continue with the build.
6. Keep VS Code Live Server running for the website. Sign in again at:
       http://127.0.0.1:5500/admin/
   Then click Bookings. If your Live Server root is the Fixora folder, use:
       http://127.0.0.1:5500/website/admin/

NEW PROTECTED API ROUTES
------------------------
GET  /api/admin/bookings          List bookings joined to customers, services,
                                 technicians and latest payment record.
GET  /api/admin/technicians       List technicians for assignment dropdown.
POST /api/admin/bookings/update   Update status and/or technician assignment.

POST update JSON:
{
  "booking_id": 1,
  "status": "Assigned",
  "technician_id": 2
}

Status values accepted:
Pending, Confirmed, Assigned, In Progress, Completed, Cancelled.
Use technician_id 0 to unassign; omit technician_id to leave the current
assignment unchanged. The existing PostgreSQL unique index continues to prevent
a technician from being assigned to two non-cancelled bookings on the same date.

IMPORTANT
---------
- All booking and technician data shown on the page is loaded from PostgreSQL.
- Admin routes require the existing Bearer admin session.
- The update is not a payment action; it does not charge customers or change payment status.
- Test with a non-critical booking first. Back up your database before testing updates.
