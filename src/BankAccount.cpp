#include "BankAccount.h"
#include "BankException.h"
#include <cmath>

BankAccount::BankAccount(const std::string& number, int ownerId, double openingBalance)
    : accountNumber(number), balance(openingBalance), status(AccountStatus::ACTIVE),
      ownerCustomerId(ownerId), transactionCount(0) {
    if (number.empty() || ownerId <= 0 || !std::isfinite(openingBalance) || openingBalance < 0.0) {
        throw InvalidAmountException("Invalid account number, owner, or opening balance.");
    }
}

BankAccount::~BankAccount() = default;

std::string BankAccount::getAccountNumber() const { return accountNumber; }
double BankAccount::getBalance() const { return balance; }
int BankAccount::getOwnerCustomerId() const { return ownerCustomerId; }
AccountStatus BankAccount::getStatus() const { return status; }
bool BankAccount::hasTransactionCapacity() const { return transactionCount < 100; }

bool BankAccount::record(const Transaction& transaction) {
    if (transactionCount >= 100) return false;
    transactions[transactionCount++] = transaction;
    return true;
}

bool BankAccount::deposit(double amount) {
    if (!std::isfinite(amount) || amount <= 0.0 || !std::isfinite(balance + amount)) {
        throw InvalidAmountException("Deposit amount must be finite, positive, and within the supported balance range.");
    }
    if (status != AccountStatus::ACTIVE) {
        throw AccountFrozenException("This account is not active.");
    }

    if (transactionCount >= 100) {
        throw BankException("Transaction capacity reached for this account.");
    }
    balance += amount;
    return record(Transaction(accountNumber + "-" + std::to_string(transactionCount + 1),
                              TransactionType::DEPOSIT, amount, "", accountNumber, balance));
}

void BankAccount::freeze() { status = AccountStatus::FROZEN; }

void BankAccount::activate() {
    if (status != AccountStatus::CLOSED) status = AccountStatus::ACTIVE;
}
