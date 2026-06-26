#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"

// ============================================================
//  DuplicateGuard — Prevents replaying the same payment twice
//  Stores last N transaction IDs + last DB row ID in flash.
// ============================================================
class DuplicateGuard {
public:
    DuplicateGuard() : _head(0), _count(0), _lastDbId(0) {
        _cache = new String[DEDUP_CACHE_SIZE];
    }

    ~DuplicateGuard() {
        delete[] _cache;
    }

    // Call once in setup() — loads persisted state from flash
    void begin() {
        _prefs.begin("payment_sp", false);
        _lastDbId = _prefs.getInt("last_id", 0);

        // Load cached transaction IDs
        String saved = _prefs.getString("tx_cache", "");
        if (saved.length() > 0) {
            int idx = 0;
            int start = 0;
            int comma = saved.indexOf(',');
            while (comma != -1 && idx < DEDUP_CACHE_SIZE) {
                _cache[idx++] = saved.substring(start, comma);
                start = comma + 1;
                comma = saved.indexOf(',', start);
            }
            if (start < (int)saved.length() && idx < DEDUP_CACHE_SIZE) {
                _cache[idx++] = saved.substring(start);
            }
            _count = idx;
            _head  = _count % DEDUP_CACHE_SIZE;
        }

        Serial.printf("[DEDUP] Loaded. LastDbId=%d, CachedTxIds=%d\n", _lastDbId, _count);
    }

    // Returns true if txId was already announced (or is empty).
    // If new, adds it to the cache and returns false.
    bool isDuplicate(const String& txId) {
        if (txId.isEmpty()) return false;

        // Search existing cache
        for (int i = 0; i < min(_count, DEDUP_CACHE_SIZE); i++) {
            if (_cache[i] == txId) return true;
        }

        // New — add to circular buffer
        _cache[_head] = txId;
        _head = (_head + 1) % DEDUP_CACHE_SIZE;
        if (_count < DEDUP_CACHE_SIZE) _count++;

        _save();
        return false;
    }

    int  getLastProcessedId()        { return _lastDbId; }
    
    void setLastProcessedId(int id)  {
        if (id > _lastDbId) {
            _lastDbId = id;
            _prefs.putInt("last_id", _lastDbId);
        }
    }

    void clear() {
        _count = 0; _head = 0; _lastDbId = 0;
        _prefs.clear();
        Serial.println("[DEDUP] Cache cleared.");
    }

private:
    String*     _cache;
    int         _head;
    int         _count;
    int         _lastDbId;
    Preferences _prefs;

    void _save() {
        String out = "";
        int total = min(_count, DEDUP_CACHE_SIZE);
        for (int i = 0; i < total; i++) {
            if (i > 0) out += ',';
            out += _cache[i];
        }
        _prefs.putString("tx_cache", out);
    }
};
