#pragma once

// ==========================================
//  Smart Payment Speaker — Configuration
//  ESP32 Bluetooth A2DP Edition
// ==========================================

// WiFi Credentials
#define WIFI_SSID         "Deva Kirubai Sweets"
#define WIFI_PASSWORD     "moses@1234"

// Supabase Project Settings
// Get from: Supabase Dashboard → Settings → API
#define SUPABASE_URL      "https://jtjzzpaeautltudlfnjb.supabase.co"
#define SUPABASE_KEY      "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6Imp0anp6cGFlYXV0bHR1ZGxmbmpiIiwicm9sZSI6ImFub24iLCJpYXQiOjE3Nzg0MDY2NTIsImV4cCI6MjA5Mzk4MjY1Mn0.t6TE-aju89pxrHyciI0GdMWD8dfFhk89KEn5eCtIeSU"
#define SUPABASE_TABLE    "payments"

// Bluetooth Settings
#define BT_SPEAKER_NAME   "S208"
#define AUDIO_VOLUME      127   // Bluetooth Volume 0-127 (Max Volume)

// Polling
#define POLL_INTERVAL_MS  1000  // Check Supabase every 1 second
#define WIFI_RETRY_DELAY  2000  // ms between WiFi retries
#define MAX_WIFI_RETRIES  20    // Retries before ESP32 restarts

// Hardware
#define LED_PIN           2     // Built-in LED on ESP32 DevKit

// Duplicate detection cache size
#define DEDUP_CACHE_SIZE  50
