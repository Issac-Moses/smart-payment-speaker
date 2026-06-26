-- ============================================================
-- Smart Payment Speaker - Supabase Schema
-- Run this in: Supabase Dashboard > SQL Editor > New Query
-- ============================================================

-- Step 1: Create the payments table
CREATE TABLE IF NOT EXISTS public.payments (
    id              SERIAL PRIMARY KEY,
    amount          NUMERIC(10, 2) NOT NULL,
    transaction_id  TEXT UNIQUE,              -- UPI ref number (for dedup)
    raw_message     TEXT,                     -- Original SMS text (for logs)
    source          TEXT DEFAULT 'sms',       -- 'sms' or 'manual'
    announced       BOOLEAN DEFAULT false,    -- Has ESP32 played this?
    created_at      TIMESTAMPTZ DEFAULT NOW() -- Auto-timestamp
);

-- Step 2: Create indexes for performance
CREATE INDEX IF NOT EXISTS idx_payments_created_at ON public.payments(created_at DESC);
CREATE INDEX IF NOT EXISTS idx_payments_announced   ON public.payments(announced);
CREATE INDEX IF NOT EXISTS idx_payments_transaction_id ON public.payments(transaction_id);

-- Step 3: Enable Row Level Security
ALTER TABLE public.payments ENABLE ROW LEVEL SECURITY;

-- Step 4: RLS Policies (allow anon key to insert and read)
-- Allow INSERT from MacroDroid (anon role)
CREATE POLICY "Allow anon insert" 
    ON public.payments 
    FOR INSERT 
    TO anon 
    WITH CHECK (true);

-- Allow SELECT from ESP32 and Dashboard (anon role)
CREATE POLICY "Allow anon select" 
    ON public.payments 
    FOR SELECT 
    TO anon 
    USING (true);

-- Allow UPDATE from ESP32 (to mark announced=true)
CREATE POLICY "Allow anon update announced" 
    ON public.payments 
    FOR UPDATE 
    TO anon 
    USING (true) 
    WITH CHECK (true);

-- Step 5: Enable Realtime for this table
-- Go to: Supabase Dashboard > Database > Replication > Add table to realtime
-- OR run this:
ALTER PUBLICATION supabase_realtime ADD TABLE public.payments;

-- ============================================================
-- Test Insert (run this to test your setup)
-- ============================================================
-- INSERT INTO public.payments (amount, transaction_id, raw_message, source)
-- VALUES (500.00, 'TEST123456', 'Test payment of Rs.500', 'manual');

-- ============================================================
-- Useful Queries
-- ============================================================

-- View all payments today:
-- SELECT * FROM public.payments 
-- WHERE created_at::date = CURRENT_DATE 
-- ORDER BY created_at DESC;

-- View unannounced payments:
-- SELECT * FROM public.payments WHERE announced = false ORDER BY id ASC;

-- Today's total:
-- SELECT SUM(amount) as total, COUNT(*) as count 
-- FROM public.payments 
-- WHERE created_at::date = CURRENT_DATE;

-- ============================================================
-- IMPORTANT: After running this schema, go to:
-- Supabase Dashboard > Settings > API
-- Copy your:
--   Project URL  → paste in config.h and app.js
--   anon key     → paste in config.h and app.js
-- ============================================================
