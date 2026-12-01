#include "StudentAccount.h"
#include "BankException.h"
#include <cmath>
#include <ctime>

StudentAccount::StudentAccount(const std::string& number, int ownerId, double openingBalance)
    : BankAccount(number, ownerId, openingBalance), studentId("STUDENT"),
      dailyWithdrawalLimit(500.0), withdrawnToday(0.0), lastWithdrawalDate() {}

bool StudentAccount::withdraw(double amount) {
    const std::time_t now = std::time(nullptr);
    std::tm local = {};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char dateBuffer[11] = {};
    std::strftime(dateBuffer, sizeof(dateBuffer), "%Y-%m-%d", &local);
    const std::string today(dateBuffer);
    if (lastWithdrawalDate != today) { withdrawnToday = 0.0; lastWithdrawalDate = today; }
    if (!std::isfinite(amount) || amount <= 0.0) throw InvalidAmountException("Withdrawal amount must be finite and greater than zero.");
    if (status != AccountStatus::ACTIVE) throw AccountFrozenException("This account is not active.");
    if (transactionCount >= 100) throw BankException("Transaction capacity reached for this account.");
    if (balance < amount || withdrawnToday + amount > dailyWithdrawalLimit) {
        throw InsufficientFundsException("Insufficient balance or daily withdrawal limit exceeded.");
    }

    balance -= amount;
    withdrawnToday += amount;
    return record(Transaction(accountNumber + "-" + std::to_string(transactionCount + 1),
                              TransactionType::WITHDRAWAL, amount, accountNumber, "", balance));
}

std::string StudentAccount::getAccountType() const { return "Student"; }
void StudentAccount::resetDailyLimit() { withdrawnToday = 0.0; }
double StudentAccount::getWithdrawnToday() const { return withdrawnToday; }
std::string StudentAccount::getLastWithdrawalDate() const { return lastWithdrawalDate; }
void StudentAccount::restoreDailyLimit(double amount, const std::string& date) {
    if (std::isfinite(amount) && amount >= 0.0 && amount <= dailyWithdrawalLimit) withdrawnToday = amount;
    lastWithdrawalDate = date;
}
