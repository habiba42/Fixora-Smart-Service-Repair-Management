-- Run in pgAdmin Query Tool to confirm the existing payment columns.
SELECT column_name, data_type, is_nullable
FROM information_schema.columns
WHERE table_schema = 'public'
  AND table_name = 'payments'
  AND column_name IN (
    'payment_id', 'booking_id', 'amount', 'payment_method',
    'payment_status', 'transaction_ref', 'payment_date'
  )
ORDER BY ordinal_position;

-- The current Fixora schema already contains these columns, so this update
-- does not require a schema migration. Do not add a duplicate payment table.
