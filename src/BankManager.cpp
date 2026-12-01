#include "BankManager.h"
#include "BankException.h"
#include "SavingsAccount.h"
#include "CurrentAccount.h"
#include "StudentAccount.h"
#include <iomanip>
#include <iostream>
#include <cctype>
#include <ctime>
#include <chrono>
#include <cmath>

BankManager::BankManager()
    : customerCount(0), accountCount(0), nextCustomerId(1001),
      nextAccountNumber(10000001) {
    for (BankAccount*& account : accounts) account = nullptr;
    loadData(fileManager);
    bool feesChanged = false;
    for (int i = 0; i < accountCount; ++i) {
        if (auto* current = dynamic_cast<CurrentAccount*>(accounts[i])) {
            const double before = current->getBalance();
            const std::string previousFeeMonth = current->getLastFeeMonth();
            current->applyMonthlyFee();
            if (current->getLastFeeMonth() != previousFeeMonth) feesChanged = true;
            if (current->getBalance() != before) {
                const std::string number = current->getAccountNumber();
                if (!fileManager.appendTransaction(Transaction(number + "-MONTHLY-FEE",
                    TransactionType::WITHDRAWAL, 10.0, number, "", current->getBalance())))
                    throw FileException("Monthly fee applied but transaction log could not be saved.");
                feesChanged = true;
            }
        }
    }
    if (feesChanged) saveAll();
}

BankManager::~BankManager() {
    for (int i = 0; i < accountCount; ++i) delete accounts[i];
}

Customer* BankManager::findCustomer(int id) {
    for (int i = 0; i < customerCount; ++i) {
        if (customers[i].getCustomerId() == id) return &customers[i];
    }
    return nullptr;
}

BankAccount* BankManager::findAccount(const std::string& number) {
    for (int i = 0; i < accountCount; ++i) {
        if (accounts[i] != nullptr && accounts[i]->getAccountNumber() == number) {
            return accounts[i];
        }
    }
    return nullptr;
}

Customer* BankManager::registerCustomer(const std::string& name, const std::string& phone,
                                        const std::string& email, const std::string& address) {
    const auto hasText = [](const std::string& value) {
        return value.find_first_not_of(" \t\r\n") != std::string::npos;
    };
    const auto containsDelimiter = [](const std::string& value) {
        return value.find('|') != std::string::npos || value.find('\n') != std::string::npos ||
               value.find('\r') != std::string::npos;
    };
    if (customerCount >= 50 || !hasText(name) || !hasText(phone) || !hasText(email) ||
        !hasText(address) || containsDelimiter(name) || containsDelimiter(phone) ||
        containsDelimiter(email) || containsDelimiter(address) ||
        email.find('@') == std::string::npos || email.find('.') == std::string::npos ||
        findCustomerByPhone(phone) != nullptr || findCustomerByEmail(email) != nullptr) {
        return nullptr;
    }

    customers[customerCount] = Customer(nextCustomerId, name, phone, email, address);
    Customer* newCustomer = &customers[customerCount++];
    ++nextCustomerId;
    try {
        saveAll();
    } catch (...) {
        customers[--customerCount] = Customer();
        --nextCustomerId;
        throw;
    }
    return newCustomer;
}

Customer* BankManager::findCustomerByPhone(const std::string& phone) {
    for (int i = 0; i < customerCount; ++i) {
        if (customers[i].getPhone() == phone) return &customers[i];
    }
    return nullptr;
}

Customer* BankManager::findCustomerByEmail(const std::string& email) {
    for (int i = 0; i < customerCount; ++i) {
        if (customers[i].getEmail() == email) return &customers[i];
    }
    return nullptr;
}

bool BankManager::updateCustomer(int customerId, const std::string& name,
                                 const std::string& phone, const std::string& email,
                                 const std::string& address) {
    Customer* customer = findCustomer(customerId);
    if (customer == nullptr) return false;
    const auto hasText = [](const std::string& value) {
        return value.find_first_not_of(" \t\r\n") != std::string::npos;
    };
    const auto containsDelimiter = [](const std::string& value) {
        return value.find('|') != std::string::npos || value.find('\n') != std::string::npos ||
               value.find('\r') != std::string::npos;
    };
    Customer* phoneOwner = findCustomerByPhone(phone);
    Customer* emailOwner = findCustomerByEmail(email);
    if (!hasText(name) || !hasText(phone) || !hasText(email) || !hasText(address) ||
        containsDelimiter(name) || containsDelimiter(phone) || containsDelimiter(email) ||
        containsDelimiter(address) || email.find('@') == std::string::npos ||
        email.find('.') == std::string::npos || (phoneOwner && phoneOwner != customer) ||
        (emailOwner && emailOwner != customer)) return false;

    // Rebuild the record so private fields remain encapsulated behind the class API.
    Customer updated(customerId, name, phone, email, address);
    for (int i = 0; i < customer->getAccountCount(); ++i) {
        updated.addAccountNumber(customer->getAccountNumber(i));
    }
    const Customer previous = *customer;
    *customer = updated;
    try {
        saveAll();
    } catch (...) {
        *customer = previous;
        throw;
    }
    return true;
}

bool BankManager::removeCustomer(int customerId) {
    for (int i = 0; i < customerCount; ++i) {
        if (customers[i].getCustomerId() == customerId) {
            if (customers[i].getAccountCount() != 0) return false;
            const Customer removed = customers[i];
            for (int j = i; j < customerCount - 1; ++j) customers[j] = customers[j + 1];
            customers[--customerCount] = Customer();
            try {
                saveAll();
            } catch (...) {
                for (int j = customerCount; j > i; --j) customers[j] = customers[j - 1];
                customers[i] = removed;
                ++customerCount;
                throw;
            }
            return true;
        }
    }
    return false;
}

BankAccount* BankManager::createAccount(int accountType, const std::string& accountNumber,
                                       int customerId, double openingBalance) const {
    // Account type codes: 1 = Savings, 2 = Current, 3 = Student.
    if (accountType == 1) {
        return new SavingsAccount(accountNumber, customerId, openingBalance);
    }
    if (accountType == 2) {
        return new CurrentAccount(accountNumber, customerId, openingBalance);
    }
    if (accountType == 3) {
        return new StudentAccount(accountNumber, customerId, openingBalance);
    }
    return nullptr;
}

bool BankManager::openAccount(int customerId, int accountType, double openingBalance) {
    Customer* owner = findCustomer(customerId);
    if (owner == nullptr || accountCount >= 100 || owner->getAccountCount() >= 5 ||
        !std::isfinite(openingBalance) || openingBalance < 0.0) return false;

    const std::string number = std::to_string(nextAccountNumber);
    BankAccount* newAccount = createAccount(accountType, number, customerId, openingBalance);
    if (newAccount == nullptr) return false;
    ++nextAccountNumber;

    if (!owner->addAccountNumber(number)) {
        delete newAccount;
        return false;
    }

    accounts[accountCount++] = newAccount;
    try {
        saveAll();
    } catch (...) {
        --accountCount;
        accounts[accountCount] = nullptr;
        owner->removeAccountNumber(number);
        delete newAccount;
        --nextAccountNumber;
        throw;
    }
    std::cout << "Account number: " << number << '\n';
    return true;
}

bool BankManager::deposit(const std::string& number, double amount) {
    BankAccount* account = findAccount(number);
    if (account == nullptr) throw AccountNotFoundException("Account not found: " + number);
    if (!account->deposit(amount)) return false;
    const std::string transactionId = number + "-" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count()) + "-D";
    if (!fileManager.appendTransaction(Transaction(transactionId, TransactionType::DEPOSIT,
                                               amount, "", number, account->getBalance())))
        throw FileException("Deposit succeeded in memory but transaction log could not be written.");
    if (!saveAll()) throw FileException("Deposit completed but account data could not be saved.");
    return true;
}

bool BankManager::withdraw(const std::string& number, double amount) {
    BankAccount* account = findAccount(number);
    if (account == nullptr) throw AccountNotFoundException("Account not found: " + number);
    if (!account->withdraw(amount)) return false;
    const std::string transactionId = number + "-" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count()) + "-W";
    if (!fileManager.appendTransaction(Transaction(transactionId, TransactionType::WITHDRAWAL,
                                               amount, number, "", account->getBalance())))
        throw FileException("Withdrawal succeeded in memory but transaction log could not be written.");
    if (!saveAll()) throw FileException("Withdrawal completed but account data could not be saved.");
    return true;
}

bool BankManager::transfer(const std::string& fromNumber, const std::string& toNumber,
                           double amount) {
    BankAccount* source = findAccount(fromNumber);
    BankAccount* destination = findAccount(toNumber);

    if (source == nullptr || destination == nullptr) {
        throw AccountNotFoundException("Source or destination account was not found.");
    }
    if (source == destination) {
        throw BankException("Source and destination accounts must be different.");
    }
    if (!std::isfinite(amount) || amount <= 0.0)
        throw InvalidAmountException("Transfer amount must be finite and greater than zero.");
    if (source->getStatus() != AccountStatus::ACTIVE ||
        destination->getStatus() != AccountStatus::ACTIVE) {
        throw AccountFrozenException("Both source and destination accounts must be active.");
    }
    if (!destination->hasTransactionCapacity()) {
        throw BankException("Destination account transaction capacity reached.");
    }
    if (!std::isfinite(destination->getBalance() + amount)) {
        throw InvalidAmountException("Transfer would exceed the destination balance limit.");
    }

    // Source-specific withdrawal rules are checked before changing the destination.
    if (!source->withdraw(amount)) return false;
    if (!destination->deposit(amount)) {
        // This should only occur if destination validation changes unexpectedly.
        throw BankException("Transfer destination rejected the validated deposit.");
    }

    const std::string transactionId = std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    if (!fileManager.appendTransaction(Transaction(fromNumber + "-" + transactionId + "-OUT",
        TransactionType::TRANSFER_OUT, amount, fromNumber, toNumber, source->getBalance())) ||
        !fileManager.appendTransaction(Transaction(toNumber + "-" + transactionId + "-IN",
        TransactionType::TRANSFER_IN, amount, fromNumber, toNumber, destination->getBalance())))
        throw FileException("Transfer completed but one or more transaction records could not be written.");
    if (!saveAll()) throw FileException("Transfer completed but account data could not be saved.");
    return true;
}


int BankManager::applySavingsInterest() {
    int updatedCount = 0;
    for (int i = 0; i < accountCount; ++i) {
        SavingsAccount* savings = dynamic_cast<SavingsAccount*>(accounts[i]);
        if (savings == nullptr || savings->getStatus() != AccountStatus::ACTIVE ||
            fileManager.hasInterestPostedToday(savings->getAccountNumber())) continue;
        const double interest = savings->applyInterest();
        if (interest <= 0.0) continue;
        const std::string number = savings->getAccountNumber();
        const std::string transactionId = number + "-INT-" +
            std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
        if (!fileManager.appendTransaction(Transaction(transactionId, TransactionType::INTEREST,
            interest, "", number, savings->getBalance())))
            throw FileException("Interest was applied but its transaction record could not be saved.");
        ++updatedCount;
    }
    if (updatedCount > 0 && !saveAll()) throw FileException("Interest applied but account data could not be saved.");
    return updatedCount;
}

void BankManager::showTransactionHistory(const std::string& accountNumber) const {
    if (accountNumber.empty()) {
        std::cout << "Account number cannot be empty.\n";
        return;
    }
    fileManager.listTransactions(accountNumber);
}

bool BankManager::freezeAccount(const std::string& number) {
    BankAccount* account = findAccount(number);
    if (account == nullptr || account->getStatus() != AccountStatus::ACTIVE) return false;
    account->freeze();
    try {
        saveAll();
    } catch (...) {
        account->activate();
        throw;
    }
    return true;
}

bool BankManager::activateAccount(const std::string& number) {
    BankAccount* account = findAccount(number);
    if (account == nullptr || account->getStatus() != AccountStatus::FROZEN) return false;
    account->activate();
    try {
        saveAll();
    } catch (...) {
        account->freeze();
        throw;
    }
    return true;
}

bool BankManager::closeAccount(const std::string& number) {
    for (int i = 0; i < accountCount; ++i) {
        if (accounts[i] != nullptr && accounts[i]->getAccountNumber() == number) {
            if (!std::isfinite(accounts[i]->getBalance()) || std::abs(accounts[i]->getBalance()) > 0.000001) return false;

            Customer* owner = findCustomer(accounts[i]->getOwnerCustomerId());
            BankAccount* closing = accounts[i];
            if (owner != nullptr) owner->removeAccountNumber(number);
            for (int j = i; j < accountCount - 1; ++j) accounts[j] = accounts[j + 1];
            accounts[--accountCount] = nullptr;
            try {
                saveAll();
            } catch (...) {
                for (int j = accountCount; j > i; --j) accounts[j] = accounts[j - 1];
                accounts[i] = closing;
                ++accountCount;
                if (owner != nullptr) owner->addAccountNumber(number);
                throw;
            }
            delete closing;
            return true;
        }
    }
    return false;
}

bool BankManager::loadData(FileManager& manager) {
    customerCount = manager.loadCustomers(customers, 50);
    nextCustomerId = 1001;

    for (int i = 0; i < customerCount; ++i) {
        if (customers[i].getCustomerId() >= nextCustomerId) {
            nextCustomerId = customers[i].getCustomerId() + 1;
        }
    }

    accountCount = manager.loadAccounts(accounts, 100);
    nextAccountNumber = 10000001;
    for (int i = 0; i < accountCount; ++i) {
        if (accounts[i] == nullptr) continue;
        Customer* owner = findCustomer(accounts[i]->getOwnerCustomerId());
        if (owner == nullptr || !owner->addAccountNumber(accounts[i]->getAccountNumber())) {
            delete accounts[i];
            for (int j = i; j < accountCount - 1; ++j) accounts[j] = accounts[j + 1];
            accounts[--accountCount] = nullptr;
            --i;
            continue;
        }
        try {
            const long loadedNumber = std::stol(accounts[i]->getAccountNumber());
            if (loadedNumber >= nextAccountNumber) nextAccountNumber = loadedNumber + 1;
        } catch (const std::exception&) {
            // Keep the default sequence if a legacy account number is non-numeric.
        }
    }
    return true;
}

bool BankManager::saveAll() {
    // Each data file is atomically replaced by FileManager. A failure is surfaced
    // instead of silently reporting a successful operation.
    const bool customersSaved = fileManager.saveCustomers(customers, customerCount);
    const bool accountsSaved = fileManager.saveAccounts(accounts, accountCount);
    if (!customersSaved || !accountsSaved)
        throw FileException("Unable to persist all BANKCORE data files.");
    return true;
}

void BankManager::showAccountBalance(const std::string& number) const {
    if (number.empty()) {
        std::cout << "Account number cannot be empty.\n";
        return;
    }
    for (int i = 0; i < accountCount; ++i) {
        const BankAccount* account = accounts[i];
        if (account == nullptr || account->getAccountNumber() != number) continue;
        std::cout << "\n========== ACCOUNT BALANCE INQUIRY ==========\n"
                  << "Account number: " << account->getAccountNumber() << "\n"
                  << "Account type: " << account->getAccountType() << "\n"
                  << "Customer ID: " << account->getOwnerCustomerId() << "\n"
                  << "Status: " << (account->getStatus() == AccountStatus::ACTIVE ? "ACTIVE" :
                                      account->getStatus() == AccountStatus::FROZEN ? "FROZEN" : "CLOSED") << "\n"
                  << "Available balance: " << std::fixed << std::setprecision(2)
                  << account->getBalance() << "\n"
                  << "=============================================\n";
        return;
    }
    std::cout << "Account not found.\n";
}

void BankManager::showCustomerFinancialSummary(int customerId) const {
    const Customer* customer = nullptr;
    for (int i = 0; i < customerCount; ++i) {
        if (customers[i].getCustomerId() == customerId) {
            customer = &customers[i];
            break;
        }
    }
    if (customer == nullptr) {
        std::cout << "Customer not found.\n";
        return;
    }

    double totalBalance = 0.0;
    int activeCount = 0;
    int frozenCount = 0;
    std::cout << "\n========== CUSTOMER FINANCIAL SUMMARY ==========\n"
              << "Customer ID: " << customer->getCustomerId() << "\n"
              << "Name: " << customer->getName() << "\n"
              << "Phone: " << customer->getPhone() << "\n"
              << "Email: " << customer->getEmail() << "\n"
              << "Accounts: " << customer->getAccountCount() << "\n";

    for (int i = 0; i < customer->getAccountCount(); ++i) {
        const std::string number = customer->getAccountNumber(i);
        const BankAccount* account = nullptr;
        for (int j = 0; j < accountCount; ++j) {
            if (accounts[j] != nullptr && accounts[j]->getAccountNumber() == number &&
                accounts[j]->getOwnerCustomerId() == customerId) {
                account = accounts[j];
                break;
            }
        }
        if (account == nullptr) continue;
        totalBalance += account->getBalance();
        if (account->getStatus() == AccountStatus::ACTIVE) ++activeCount;
        else if (account->getStatus() == AccountStatus::FROZEN) ++frozenCount;
        std::cout << " - " << number << " | " << account->getAccountType()
                  << " | " << (account->getStatus() == AccountStatus::ACTIVE ? "ACTIVE" : "FROZEN")
                  << " | Balance: " << std::fixed << std::setprecision(2)
                  << account->getBalance() << "\n";
    }
    std::cout << "Active accounts: " << activeCount << "\n"
              << "Frozen accounts: " << frozenCount << "\n"
              << "Combined balance: " << std::fixed << std::setprecision(2)
              << totalBalance << "\n"
              << "=================================================\n";
}

void BankManager::listCustomers() const {
    std::cout << "\nCUSTOMERS\n";
    if (customerCount == 0) {
        std::cout << "No customers registered yet. Use option 1 to register a customer.\n";
        return;
    }
    for (int i = 0; i < customerCount; ++i) {
        std::cout << customers[i].getCustomerId() << " | " << customers[i].getName()
                  << " | Accounts: " << customers[i].getAccountCount() << '\n';
    }
}

void BankManager::listAccounts() const {
    std::cout << "\nACCOUNTS\n";
    if (accountCount == 0) {
        std::cout << "No accounts available yet.\n";
        return;
    }
    for (int i = 0; i < accountCount; ++i) {
        if (accounts[i] != nullptr) {
            std::cout << accounts[i]->getAccountNumber() << " | "
                      << accounts[i]->getAccountType() << " | Owner ID: "
                      << accounts[i]->getOwnerCustomerId() << " | Status: "
                      << (accounts[i]->getStatus() == AccountStatus::ACTIVE ? "ACTIVE" :
                          accounts[i]->getStatus() == AccountStatus::FROZEN ? "FROZEN" : "CLOSED")
                      << " | Balance: " << std::fixed << std::setprecision(2) << accounts[i]->getBalance() << '\n';
        }
    }
}

void BankManager::generateDailyReport() const {
    double totalBalance = 0.0;
    double savingsBalance = 0.0;
    double currentBalance = 0.0;
    double studentBalance = 0.0;
    int activeCount = 0;
    int frozenCount = 0;

    for (int i = 0; i < accountCount; ++i) {
        const BankAccount* account = accounts[i];
        if (account == nullptr) continue;
        const double balance = account->getBalance();
        totalBalance += balance;
        const std::string type = account->getAccountType();
        if (type == "Savings") savingsBalance += balance;
        else if (type == "Current") currentBalance += balance;
        else if (type == "Student") studentBalance += balance;
        if (account->getStatus() == AccountStatus::ACTIVE) ++activeCount;
        else if (account->getStatus() == AccountStatus::FROZEN) ++frozenCount;
    }

    std::cout << "\n========== BANKCORE DAILY REPORT ==========\n"
              << "Customers: " << customerCount << "\nAccounts: " << accountCount
              << "\nActive accounts: " << activeCount
              << "\nFrozen accounts: " << frozenCount
              << "\nSavings balance: " << std::fixed << std::setprecision(2) << savingsBalance
              << "\nCurrent balance: " << currentBalance
              << "\nStudent balance: " << studentBalance
              << "\nTotal balance: " << totalBalance
              << "\n===========================================\n";
}

bool BankManager::backupData() const {
    return fileManager.backupData();
}

bool BankManager::exportAccountStatement(const std::string& accountNumber) const {
    bool exists = false;
    for (int i = 0; i < accountCount; ++i) {
        if (accounts[i] != nullptr && accounts[i]->getAccountNumber() == accountNumber) {
            exists = true;
            break;
        }
    }
    return exists && fileManager.exportAccountStatement(accountNumber);
}
