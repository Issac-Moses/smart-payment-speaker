#pragma once
#include <Arduino.h>
#include <vector>

// ============================================================
//  Number to Words — Converts amount to list of audio files
// ============================================================

inline std::vector<String> amountToWordSequence(int amount) {
    std::vector<String> seq;
    
    // Safety clamp (we only generate audio for up to 10000)
    if (amount <= 0 || amount > 10000) return seq;

    // Fix for Bluetooth audio clipping: Play a silent file first to wake up the speaker
    seq.push_back("silent");

    auto addWord = [&](const String& word) {
        seq.push_back(word);
    };

    auto convertUnder100 = [&](int n) {
        const char* words[] = {"", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", 
                               "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", 
                               "sixteen", "seventeen", "eighteen", "nineteen"};
        const char* tens[] = {"", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"};
        
        if (n == 0) return;
        if (n < 20) {
            addWord(words[n]);
        } else {
            addWord(tens[n / 10]);
            if (n % 10 != 0) {
                addWord(words[n % 10]);
            }
        }
    };

    auto convertHundreds = [&](int n) {
        if (n >= 100) {
            convertUnder100(n / 100);
            addWord("hundred");
            n %= 100;
        }
        convertUnder100(n);
    };

    if (amount == 10000) {
        addWord("ten");
        addWord("thousand");
    } 
    else if (amount >= 1000) {
        convertUnder100(amount / 1000);
        addWord("thousand");
        convertHundreds(amount % 1000);
    } 
    else {
        convertHundreds(amount);
    }

    addWord("rupees");
    addWord("received");
    
    return seq;
}
