#ifndef STUDENT_ACCOUNT_H
#define STUDENT_ACCOUNT_H

#include "BankAccount.h"

class StudentAccount : public BankAccount {
private:
    std::string studentId;
    double dailyWithdrawalLimit;
    double withdrawnToday;
    std::string lastWithdrawalDate;

public:
    StudentAccount(const std::string& number, int ownerId, double openingBalance);
    bool withdraw(double amount) override;
    std::string getAccountType() const override;
    void resetDailyLimit();
    double getWithdrawnToday() const;
    std::string getLastWithdrawalDate() const;
    void restoreDailyLimit(double amount, const std::string& date);
};

#endif // STUDENT_ACCOUNT_H
