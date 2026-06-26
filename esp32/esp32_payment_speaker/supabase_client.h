#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include <vector>
#include "config.h"

// ============================================================
//  SupabaseClient — Handles REST API communication
// ============================================================

struct PaymentRecord {
    int id;
    float amount;
    String transactionId;
    String createdAt;
};

class SupabaseClient {
public:
    SupabaseClient() {}

    void begin() {
        _client.setInsecure();
        _client.setHandshakeTimeout(30000);
        _client.setTimeout(8000);
        _http.setReuse(true); // Keep connection alive!
    }

    // Fetch payments with id > lastId that haven't been announced
    std::vector<PaymentRecord> fetchNewPayments(int lastId) {
        std::vector<PaymentRecord> payments;
        if (WiFi.status() != WL_CONNECTED) return payments;

        String url = String(SUPABASE_URL) + "/rest/v1/" + SUPABASE_TABLE + 
                     "?select=id,amount,transaction_id,created_at" +
                     "&id=gt." + String(lastId) + 
                     "&announced=is.false" +
                     "&order=id.asc&limit=10";

        _http.begin(_client, url);
        _addHeaders(_http);
        
        int httpCode = _http.GET();
        if (httpCode == HTTP_CODE_OK) {
            String payload = _http.getString();
            DynamicJsonDocument doc(4096);
            DeserializationError error = deserializeJson(doc, payload);
            
            if (!error) {
                JsonArray arr = doc.as<JsonArray>();
                for (JsonObject obj : arr) {
                    PaymentRecord p;
                    p.id = obj["id"].as<int>();
                    p.amount = obj["amount"].as<float>();
                    p.transactionId = obj["transaction_id"].as<String>();
                    p.createdAt = obj["created_at"].as<String>();
                    payments.push_back(p);
                }
            }
        } else {
            Serial.printf("[SUPABASE] GET connection error: %s (Code: %d)\n", _http.errorToString(httpCode).c_str(), httpCode);
            Serial.printf("[DEBUG] Free Heap: %d bytes\n", ESP.getFreeHeap());
            Serial.println("[SUPABASE] TLS Connection lost! Rebooting to recover memory...");
            delay(1000);
            ESP.restart(); // Restart to get a clean heap for TLS
        }
        
        // DO NOT _http.end() or _client.stop() because we want to reuse the connection
        return payments;
    }

    bool markAnnounced(int paymentId) {
        if (WiFi.status() != WL_CONNECTED) return false;

        String url = String(SUPABASE_URL) + "/rest/v1/" + SUPABASE_TABLE + "?id=eq." + String(paymentId);
        
        _http.begin(_client, url);
        _addHeaders(_http);
        _http.addHeader("Prefer", "return=minimal");

        String payload = "{\"announced\":true}";
        int httpCode = _http.PATCH(payload);
        
        bool success = (httpCode == 200 || httpCode == 204);
        return success;
    }

private:
    WiFiClientSecure _client;
    HTTPClient _http;

    void _addHeaders(HTTPClient& http) {
        http.addHeader("apikey", SUPABASE_KEY);
        http.addHeader("Authorization", String("Bearer ") + SUPABASE_KEY);
        http.addHeader("Content-Type", "application/json");
        http.addHeader("Connection", "keep-alive");
    }
};
