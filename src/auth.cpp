#include "auth.h"
#include <fstream>
#include <iostream>

// FNV-1a 64-bit hash - fast and portable, PIN never stored as plain text
uint64_t Auth::hashPin(const std::string& pin) {
    uint64_t hash = 14695981039346656037ULL;
    for (unsigned char ch : pin) {
        hash ^= ch;
        hash *= 1099511628211ULL;
    }
    return hash;
}

Auth::Auth(const std::string& path) : path_(path) { load(); }

void Auth::load() {
    std::ifstream f(path_);
    if (!f) { pinSet_ = false; return; }
    std::string line;
    if (std::getline(f, line) && !line.empty()) {
        try { storedHash_ = std::stoull(line); pinSet_ = true; }
        catch (...) { pinSet_ = false; }
    }
}

void Auth::save() const {
    std::ofstream f(path_);
    if (pinSet_) f << storedHash_ << '\n';
}

bool Auth::isPinSet() const { return pinSet_; }

std::string Auth::readPin(const std::string& prompt) const {
    std::cout << prompt;
    std::string pin;
    std::getline(std::cin, pin);
    return pin;
}

bool Auth::authenticate() {
    if (!pinSet_) return true;
    std::cout << "\n  PIN REQUIRED\n";
    for (int tries = 3; tries > 0; --tries) {
        std::string pin = readPin("  Enter PIN: ");
        if (hashPin(pin) == storedHash_) {
            std::cout << "  Authenticated.\n";
            return true;
        }
        std::cout << "  Wrong PIN. " << (tries - 1) << " attempt(s) left.\n";
    }
    std::cout << "  Access denied.\n";
    return false;
}

bool Auth::setupPin() {
    std::cout << "\n  Set a PIN to protect this account.\n"
              << "  (Press Enter with no input to skip)\n\n";
    std::string pin = readPin("  New PIN: ");
    if (pin.empty()) {
        std::cout << "  Skipped - no PIN set.\n";
        return false;
    }
    std::string confirm = readPin("  Confirm PIN: ");
    if (pin != confirm) {
        std::cout << "  PINs do not match. Cancelled.\n";
        return false;
    }
    storedHash_ = hashPin(pin);
    pinSet_     = true;
    save();
    std::cout << "  PIN set.\n";
    return true;
}

bool Auth::changePin() {
    if (pinSet_) {
        std::string old = readPin("  Current PIN: ");
        if (hashPin(old) != storedHash_) {
            std::cout << "  Incorrect PIN.\n";
            return false;
        }
    }
    std::string pin = readPin("  New PIN (Enter to cancel): ");
    if (pin.empty()) { std::cout << "  Cancelled.\n"; return false; }
    std::string confirm = readPin("  Confirm new PIN: ");
    if (pin != confirm) { std::cout << "  PINs do not match.\n"; return false; }
    storedHash_ = hashPin(pin);
    pinSet_     = true;
    save();
    std::cout << "  PIN updated.\n";
    return true;
}

bool Auth::removePin() {
    if (!pinSet_) { std::cout << "  No PIN is set.\n"; return false; }
    std::string pin = readPin("  Enter current PIN to remove it: ");
    if (hashPin(pin) != storedHash_) {
        std::cout << "  Incorrect PIN.\n";
        return false;
    }
    pinSet_     = false;
    storedHash_ = 0;
    save();
    std::cout << "  PIN removed.\n";
    return true;
}
