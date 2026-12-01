#include "CurrentAccount.h"
#include "BankException.h"
#include <cmath>
#include <ctime>

CurrentAccount::CurrentAccount(const std::string& number, int ownerId, double openingBalance)
    : BankAccount(number, ownerId, openingBalance), overdraftLimit(1000.0), monthlyFee(10.0), lastFeeMonth() {
    const std::time_t now = std::time(nullptr);
    std::tm local = {};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char monthBuffer[8] = {};
    std::strftime(monthBuffer, sizeof(monthBuffer), "%Y-%m", &local);
    lastFeeMonth = monthBuffer;
}

bool CurrentAccount::withdraw(double amount) {
    if (!std::isfinite(amount) || amount <= 0.0) throw InvalidAmountException("Withdrawal amount must be finite and greater than zero.");
    if (status != AccountStatus::ACTIVE) throw AccountFrozenException("This account is not active.");
    if (transactionCount >= 100) throw BankException("Transaction capacity reached for this account.");
    if (balance - amount < -overdraftLimit) {
        throw InsufficientFundsException("Current account overdraft limit exceeded.");
    }

    balance -= amount;
    return record(Transaction(accountNumber + "-" + std::to_string(transactionCount + 1),
                              TransactionType::WITHDRAWAL, amount, accountNumber, "", balance));
}

std::string CurrentAccount::getAccountType() const { return "Current"; }

void CurrentAccount::applyMonthlyFee() {
    const std::time_t now = std::time(nullptr);
    std::tm local = {};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char monthBuffer[8] = {};
    std::strftime(monthBuffer, sizeof(monthBuffer), "%Y-%m", &local);
    const std::string currentMonth(monthBuffer);
    if (lastFeeMonth == currentMonth) return;
    if (status != AccountStatus::ACTIVE) return;
    // Record the month even when the balance is too low; never retry and charge
    // repeatedly during the same month.
    lastFeeMonth = currentMonth;
    if (balance >= monthlyFee && transactionCount < 100) {
        balance -= monthlyFee;
        record(Transaction(accountNumber + "-FEE-" + currentMonth, TransactionType::WITHDRAWAL,
                           monthlyFee, accountNumber, "", balance));
    }
}
std::string CurrentAccount::getLastFeeMonth() const { return lastFeeMonth; }
void CurrentAccount::restoreLastFeeMonth(const std::string& month) { lastFeeMonth = month; }
