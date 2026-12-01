#include "Authentication.h"
#include <sodium.h>
#include <stdexcept>

namespace {
void ensureSodiumReady() {
    static const int initialized = sodium_init();
    if (initialized < 0) {
        throw std::runtime_error("Unable to initialize libsodium.");
    }
}

std::string hashPassword(const std::string& password) {
    ensureSodiumReady();
    char hash[crypto_pwhash_STRBYTES] = {};
    if (crypto_pwhash_str(hash, password.c_str(),
                          static_cast<unsigned long long>(password.size()),
                          crypto_pwhash_OPSLIMIT_INTERACTIVE,
                          crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        throw std::runtime_error("Password hashing failed (insufficient memory or system resources).");
    }
    return std::string(hash);
}

bool passwordMatches(const std::string& storedHash, const std::string& password) {
    ensureSodiumReady();
    if (storedHash.empty()) return false;
    return crypto_pwhash_str_verify(storedHash.c_str(), password.c_str(),
                                    static_cast<unsigned long long>(password.size())) == 0;
}
}

Authentication::Authentication()
    : username("admin"), passwordHash(hashPassword("admin123")), role(UserRole::ADMIN),
      customerId(-1), failedAttempts(0), authenticated(false), locked(false) {}

Authentication::Authentication(const std::string& user, const std::string& password,
                               UserRole userRole, int id)
    : username(user), passwordHash(hashPassword(password)), role(userRole), customerId(id),
      failedAttempts(0), authenticated(false), locked(false) {}

bool Authentication::login(const std::string& user, const std::string& password) {
    if (locked || authenticated) return false;
    if (user == username && passwordMatches(passwordHash, password)) {
        failedAttempts = 0;
        authenticated = true;
        return true;
    }
    ++failedAttempts;
    if (failedAttempts >= MAX_FAILED_ATTEMPTS) locked = true;
    return false;
}

void Authentication::logout() { authenticated = false; }

bool Authentication::verifyPIN(const std::string& pin) const {
    return authenticated && passwordMatches(passwordHash, pin);
}

bool Authentication::changePassword(const std::string& oldPassword,
                                    const std::string& newPassword) {
    if (!authenticated || !passwordMatches(passwordHash, oldPassword) ||
        newPassword.size() < 8 || newPassword == oldPassword) return false;
    passwordHash = hashPassword(newPassword);
    return true;
}

bool Authentication::isAdmin() const { return authenticated && role == UserRole::ADMIN; }
bool Authentication::isAuthenticated() const { return authenticated; }
bool Authentication::isLocked() const { return locked; }
int Authentication::getFailedAttempts() const { return failedAttempts; }
int Authentication::getCustomerId() const { return customerId; }
