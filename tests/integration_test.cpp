#include "BankManager.h"
#include "Authentication.h"
#include "BankException.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>

int main() {
    std::filesystem::remove_all("data");
    std::filesystem::create_directories("data");

    std::string accountNumber;
    {
        BankManager bank;
        Customer* customer = bank.registerCustomer(
            "Integration Test", "01000000000", "integration@example.com", "Test Address");
        assert(customer != nullptr);
        const int customerId = customer->getCustomerId();
        assert(bank.registerCustomer("Duplicate", "01000000000", "other@example.com", "Address") == nullptr);
        assert(bank.openAccount(customerId, 1, 10000.0));
        accountNumber = "10000001";
        assert(bank.findAccount(accountNumber) != nullptr);
        assert(std::abs(bank.findAccount(accountNumber)->getBalance() - 10000.0) < 0.001);

        assert(bank.deposit(accountNumber, 1000.0));
        assert(bank.withdraw(accountNumber, 500.0));
        assert(std::abs(bank.findAccount(accountNumber)->getBalance() - 10500.0) < 0.001);
        assert(bank.applySavingsInterest() == 1);
        assert(std::abs(bank.findAccount(accountNumber)->getBalance() - 10815.0) < 0.001);
        // Re-running the manual interest option on the same day must not compound again.
        assert(bank.applySavingsInterest() == 0);
        assert(std::abs(bank.findAccount(accountNumber)->getBalance() - 10815.0) < 0.001);

        Customer* secondCustomer = bank.registerCustomer(
            "Second Customer", "01000000001", "second@example.com", "Second Address");
        assert(secondCustomer != nullptr);
        assert(bank.openAccount(secondCustomer->getCustomerId(), 2, 1000.0));
        const std::string secondAccountNumber = "10000002";
        assert(bank.freezeAccount(secondAccountNumber));
        const double sourceBeforeRejectedTransfer = bank.findAccount(accountNumber)->getBalance();
        bool frozenDestinationRejected = false;
        try { bank.transfer(accountNumber, secondAccountNumber, 100.0); }
        catch (const AccountFrozenException&) { frozenDestinationRejected = true; }
        assert(frozenDestinationRejected);
        assert(std::abs(bank.findAccount(accountNumber)->getBalance() - sourceBeforeRejectedTransfer) < 0.001);
        assert(bank.activateAccount(secondAccountNumber));

        Customer* studentCustomer = bank.registerCustomer(
            "Student Customer", "01000000002", "student@example.com", "Student Address");
        assert(studentCustomer != nullptr);
        assert(bank.openAccount(studentCustomer->getCustomerId(), 3, 2000.0));
        const std::string studentAccountNumber = "10000003";
        assert(bank.withdraw(studentAccountNumber, 300.0));
        assert(std::abs(bank.findAccount(studentAccountNumber)->getBalance() - 1700.0) < 0.001);

        assert(bank.freezeAccount(accountNumber));
        bool frozenDepositRejected = false;
        try { bank.deposit(accountNumber, 10.0); }
        catch (const AccountFrozenException&) { frozenDepositRejected = true; }
        assert(frozenDepositRejected);
        assert(bank.activateAccount(accountNumber));
        assert(bank.exportAccountStatement(accountNumber));
        assert(bank.backupData());
    }

    {
        BankManager reloaded;
        BankAccount* account = reloaded.findAccount(accountNumber);
        assert(account != nullptr);
        assert(std::abs(account->getBalance() - 10815.0) < 0.001);
        assert(account->getStatus() == AccountStatus::ACTIVE);
        assert(reloaded.findCustomer(1001) != nullptr);
        assert(reloaded.findCustomer(1001)->hasAccountNumber(accountNumber));
        assert(reloaded.findAccount("10000003") != nullptr);
        bool persistedStudentLimit = false;
        try { reloaded.withdraw("10000003", 250.0); }
        catch (const InsufficientFundsException&) { persistedStudentLimit = true; }
        assert(persistedStudentLimit);
        assert(reloaded.freezeAccount(accountNumber));
        assert(reloaded.activateAccount(accountNumber));
    }

    Authentication auth;
    assert(!auth.isAuthenticated());
    assert(!auth.login("admin", "wrong-password"));
    assert(auth.getFailedAttempts() == 1);
    assert(auth.login("admin", "admin123"));
    assert(auth.isAdmin());
    assert(auth.verifyPIN("admin123"));
    assert(!auth.verifyPIN("wrong-pin"));
    assert(auth.changePassword("admin123", "BankCore#2027"));
    assert(!auth.verifyPIN("admin123"));
    assert(auth.verifyPIN("BankCore#2027"));
    auth.logout();
    assert(!auth.isAuthenticated());
    assert(auth.login("admin", "BankCore#2027"));
    auth.logout();

    Authentication lockedAuth;
    for (int i = 0; i < 5; ++i) assert(!lockedAuth.login("admin", "incorrect"));
    assert(lockedAuth.isLocked());
    assert(!lockedAuth.login("admin", "admin123"));

    Authentication customerAuth("customer1", "Customer#123", UserRole::CUSTOMER, 1001);
    assert(customerAuth.login("customer1", "Customer#123"));
    assert(customerAuth.getCustomerId() == 1001);

    assert(std::filesystem::exists("data/customers.txt.bak"));
    assert(std::filesystem::exists("data/accounts.txt.bak"));
    assert(std::filesystem::exists("data/transactions.txt"));
    assert(std::filesystem::exists("data/statements/10000001.txt"));

    std::cout << "BANKCORE integration tests passed.\n";
    return 0;
}
