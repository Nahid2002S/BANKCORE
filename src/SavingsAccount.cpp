#include "SavingsAccount.h"
#include "BankException.h"
#include <cmath>

SavingsAccount::SavingsAccount(const std::string& number, int ownerId, double openingBalance)
    : BankAccount(number, ownerId, openingBalance), interestRate(0.03), minimumBalance(500.0) {}

bool SavingsAccount::withdraw(double amount) {
    if (!std::isfinite(amount) || amount <= 0.0) throw InvalidAmountException("Withdrawal amount must be finite and greater than zero.");
    if (status != AccountStatus::ACTIVE) throw AccountFrozenException("This account is not active.");
    if (transactionCount >= 100) throw BankException("Transaction capacity reached for this account.");
    if (balance - amount < minimumBalance) {
        throw InsufficientFundsException("Savings account minimum balance would be violated.");
    }

    balance -= amount;
    return record(Transaction(accountNumber + "-" + std::to_string(transactionCount + 1),
                              TransactionType::WITHDRAWAL, amount, accountNumber, "", balance));
}

std::string SavingsAccount::getAccountType() const { return "Savings"; }
double SavingsAccount::calculateInterest() const {
    if (status != AccountStatus::ACTIVE || balance < minimumBalance) return 0.0;
    return balance * interestRate;
}

double SavingsAccount::applyInterest() {
    if (status != AccountStatus::ACTIVE) {
        throw AccountFrozenException("Interest cannot be applied to an inactive account.");
    }
    if (transactionCount >= 100) {
        throw BankException("Transaction capacity reached for this account.");
    }
    const double interest = calculateInterest();
    if (interest <= 0.0) return 0.0;
    if (!std::isfinite(balance + interest)) {
        throw InvalidAmountException("Interest would exceed the supported balance range.");
    }
    balance += interest;
    record(Transaction(accountNumber + "-INT-" + std::to_string(transactionCount + 1),
                       TransactionType::INTEREST, interest, "", accountNumber, balance));
    return interest;
}
