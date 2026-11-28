#include "Authentication.h"

Authentication::Authentication()
    : username("admin"), passwordHash("admin123"), role(UserRole::ADMIN),
      customerId(-1), failedAttempts(0), authenticated(false), locked(false) {}

Authentication::Authentication(const std::string& user, const std::string& password,
                               UserRole userRole, int id)
    : username(user), passwordHash(password), role(userRole), customerId(id),
      failedAttempts(0), authenticated(false), locked(false) {}

bool Authentication::login(const std::string& user, const std::string& password) {
    if (locked || authenticated) return false;
    if (user == username && password == passwordHash) {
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
    return authenticated && pin == passwordHash;
}

bool Authentication::changePassword(const std::string& oldPassword,
                                    const std::string& newPassword) {
    if (!authenticated || oldPassword != passwordHash || newPassword.size() < 8) return false;
    if (newPassword == oldPassword) return false;
    passwordHash = newPassword;
    return true;
}

bool Authentication::isAdmin() const { return authenticated && role == UserRole::ADMIN; }
bool Authentication::isAuthenticated() const { return authenticated; }
bool Authentication::isLocked() const { return locked; }
int Authentication::getFailedAttempts() const { return failedAttempts; }
int Authentication::getCustomerId() const { return customerId; }
