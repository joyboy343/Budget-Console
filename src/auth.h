#pragma once
#include <cstdint>
#include <string>

/**
 * Simple PIN protection.  The PIN is stored as an FNV-1a hash in pin.txt.
 * Not cryptographically strong — intended to prevent casual access, not
 * determined attackers.
 */
class Auth {
public:
    explicit Auth(const std::string& pinFile);

    bool isPinSet() const;
    bool authenticate();   // true if no PIN or correct PIN entered
    bool setupPin();       // prompt to create a new PIN
    bool changePin();      // verify old PIN then set a new one
    bool removePin();      // verify PIN then delete it

private:
    std::string   path_;
    bool          pinSet_     = false;
    uint64_t      storedHash_ = 0;

    void     load();
    void     save() const;
    static uint64_t    hashPin(const std::string& pin);
    std::string readPin(const std::string& prompt) const;
};
