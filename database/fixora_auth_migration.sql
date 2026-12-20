-- Run this in PostgreSQL database: fixora_db
-- Safe to run more than once.

ALTER TABLE customers
    ADD COLUMN IF NOT EXISTS password_hash VARCHAR(255);

ALTER TABLE customers
    ADD COLUMN IF NOT EXISTS created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP;

CREATE TABLE IF NOT EXISTS customer_sessions (
    session_id SERIAL PRIMARY KEY,
    customer_id INT NOT NULL REFERENCES customers(customer_id) ON DELETE CASCADE,
    token_hash VARCHAR(64) NOT NULL UNIQUE,
    expires_at TIMESTAMP NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE UNIQUE INDEX IF NOT EXISTS customers_email_unique_idx
    ON customers (LOWER(email))
    WHERE email IS NOT NULL;

CREATE INDEX IF NOT EXISTS customer_sessions_expires_at_idx
    ON customer_sessions (expires_at);

-- One active booking per technician per date.
-- Your current sample bookings use different dates, so this should be safe.
-- If this index fails, check duplicate technician/date bookings first:
-- SELECT technician_id, booking_date, COUNT(*)
-- FROM bookings
-- WHERE status <> 'Cancelled'
-- GROUP BY technician_id, booking_date
-- HAVING COUNT(*) > 1;

CREATE UNIQUE INDEX IF NOT EXISTS bookings_technician_date_unique_idx
    ON bookings (technician_id, booking_date)
    WHERE status <> 'Cancelled';

-- Remove expired sessions periodically (optional maintenance).
DELETE FROM customer_sessions WHERE expires_at <= CURRENT_TIMESTAMP;
   


-- ==========================================
-- FIXORA: ADMIN AUTHENTICATION
-- ==========================================

CREATE TABLE IF NOT EXISTS admins (
    admin_id SERIAL PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    email VARCHAR(150) NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    is_active BOOLEAN DEFAULT TRUE,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE UNIQUE INDEX IF NOT EXISTS admins_email_unique_idx
ON admins (LOWER(email));


-- ==========================================
-- FIXORA: ADMIN SESSIONS
-- ==========================================

CREATE TABLE IF NOT EXISTS admin_sessions (
    session_id SERIAL PRIMARY KEY,
    admin_id INT NOT NULL REFERENCES admins(admin_id)
        ON DELETE CASCADE,
    token_hash VARCHAR(64) NOT NULL UNIQUE,
    expires_at TIMESTAMP NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX IF NOT EXISTS admin_sessions_expires_at_idx
ON admin_sessions(expires_at);


-- ==========================================
-- FIXORA: TECHNICIAN AUTHENTICATION
-- ==========================================

ALTER TABLE technicians
ADD COLUMN IF NOT EXISTS password_hash VARCHAR(255);


-- ==========================================
-- FIXORA: TECHNICIAN SESSIONS
-- ==========================================

CREATE TABLE IF NOT EXISTS technician_sessions (
    session_id SERIAL PRIMARY KEY,
    technician_id INT NOT NULL
        REFERENCES technicians(technician_id) ON DELETE CASCADE,
    token_hash VARCHAR(64) NOT NULL UNIQUE,
    expires_at TIMESTAMP NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX IF NOT EXISTS technician_sessions_expires_at_idx
ON technician_sessions(expires_at);
