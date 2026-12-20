FIXORA QUICK WEBSITE + TECHNICIAN PORTAL UPDATE
================================================

This is a targeted update for your existing Fixora project. It does not include
your local config.json, database password, Store ID or Store Password.

WHAT THIS UPDATE CHANGES
------------------------
1. Removes hard-coded homepage ratings/availability claims.
2. Loads service cards from the live /api/services PostgreSQL endpoint.
3. Makes the three "How it works" steps clickable and connects them to the
   service list and customer booking history.
4. Replaces the dummy "Become a professional" toast with a real technician
   registration/login page.
5. Adds technician authentication, session handling, assigned-job listing and
   job status updates to the Drogon backend.
6. Adds admin approval for self-registered technicians in Admin > Technicians.
7. Shows only approved technicians in the customer booking selector.
8. Makes payment initiation errors visible instead of hiding the real message.
9. Shows bKash/Nagad retry actions for bookings whose payment is Not paid,
   Failed or Cancelled. A payment is never marked successful without gateway
   verification.

INSTALLATION
------------
A. BACK UP FIRST
   Make a copy of your current Fixora folder or at least back up:
   - backend/main.cpp
   - website/index.html
   - website/app.js
   - website/styles.css
   - website/admin/admin.css
   - website/admin/technicians.html
   - website/admin/technicians.js

B. RUN THE DATABASE MIGRATION
   1. Open pgAdmin.
   2. Select fixora_db and open Query Tool.
   3. Open database/technician_portal_migration.sql from this update.
   4. Execute the full SQL script.
   Existing technicians remain approved. New self-registered technicians
   enter the system as Awaiting approval.

C. COPY THE UPDATE FILES
   Extract this ZIP and merge its folders into your existing Fixora project
   root (the folder containing backend, database and website).
   Allow replacement of the listed files. Do NOT replace backend/config.json.

D. REBUILD THE BACKEND
   In MSYS2:
       cd ~/Fixora/backend
       taskkill //F //IM fixora_backend.exe
       cmake --build build
       ./build/fixora_backend.exe

   If taskkill says the process was not found, continue with the build.

E. OPEN THE WEBSITE
   Use VS Code Live Server or your existing local web server.
   Customer website:
       http://127.0.0.1:5500/website/index.html
   Technician registration/login:
       http://127.0.0.1:5500/website/technician.html
   Admin technician management:
       http://127.0.0.1:5500/website/admin/technicians.html

TECHNICIAN TEST
---------------
1. Open technician.html and register a test technician with name, email,
   phone and password (minimum 8 characters).
2. Open Admin > Technicians and refresh.
3. Find the new Awaiting approval row and click Approve.
4. Return to technician.html and log in.
5. The technician can see assigned jobs and update a job from Pending /
   Confirmed / Assigned to In Progress, then from In Progress to Completed.

PAYMENT TEST NOTES
------------------
- Cash After Service remains supported by the existing implementation.
- bKash/Nagad payment retry can be offered for Not paid, Failed or Cancelled
  attempts. It still requires valid SSLCommerz merchant credentials.
- Your earlier tests showed the Sandbox host timing out on port 443. This
  update cannot remove an ISP/server connectivity block. Do not use Live mode
  until Sandbox transaction initiation, validation and callbacks are tested.
- The customer browser must not be treated as proof of payment. The backend
  must verify every online transaction with SSLCommerz.

IMPORTANT
---------
This is a targeted functional upgrade, not a claim that the whole marketplace
is production-ready. The technician account is intentionally gated by admin
approval. The current booking flow still lets the customer select one
technician directly; quotation comparison and a full provider bidding system
are a separate development phase.
