-- Fixora technician self-registration, approval and session support.
-- Run this once in pgAdmin Query Tool against fixora_db.
-- Existing technician rows remain approved so current bookings are not disrupted.

ALTER TABLE technicians
    ADD COLUMN IF NOT EXISTS email VARCHAR(150);

ALTER TABLE technicians
    ADD COLUMN IF NOT EXISTS password_hash VARCHAR(255);

ALTER TABLE technicians
    ADD COLUMN IF NOT EXISTS is_approved BOOLEAN NOT NULL DEFAULT TRUE;

ALTER TABLE technicians
    ADD COLUMN IF NOT EXISTS created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP;

CREATE UNIQUE INDEX IF NOT EXISTS technicians_email_unique_idx
    ON technicians (LOWER(email))
    WHERE email IS NOT NULL AND email <> '';

CREATE TABLE IF NOT EXISTS technician_sessions (
    session_id SERIAL PRIMARY KEY,
    technician_id INT NOT NULL REFERENCES technicians(technician_id) ON DELETE CASCADE,
    token_hash VARCHAR(64) NOT NULL UNIQUE,
    expires_at TIMESTAMP NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX IF NOT EXISTS technician_sessions_expires_at_idx
    ON technician_sessions (expires_at);

-- New self-registrations are inserted as is_approved = FALSE by the API.
-- Existing technician accounts keep the default TRUE approval state.
