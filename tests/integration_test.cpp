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
        assert(reloaded.freezeAccount(accountNumber));
        assert(reloaded.activateAccount(accountNumber));
    }

    Authentication auth;
    assert(!auth.isAuthenticated());
    assert(auth.login("admin", "admin123"));
    assert(auth.isAdmin());
    auth.logout();
    assert(!auth.isAuthenticated());

    assert(std::filesystem::exists("data/customers.txt.bak"));
    assert(std::filesystem::exists("data/accounts.txt.bak"));
    assert(std::filesystem::exists("data/transactions.txt"));
    assert(std::filesystem::exists("data/statements/10000001.txt"));

    std::cout << "BANKCORE integration tests passed.\n";
    return 0;
}
