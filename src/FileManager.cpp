#include "FileManager.h"
#include "BankException.h"
#include "SavingsAccount.h"
#include "CurrentAccount.h"
#include "StudentAccount.h"
#include "SavingsAccount.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <cctype>
#include <ctime>
#include <cmath>
#include <limits>

FileManager::FileManager()
    : customerFile("data/customers.txt"), accountFile("data/accounts.txt"),
      transactionFile("data/transactions.txt") {
    std::filesystem::create_directories("data");
}

bool FileManager::saveCustomers(const Customer customers[], int count) const {
    const std::string temporary = customerFile + ".tmp";
    {
        std::ofstream file(temporary, std::ios::trunc);
        if (!file) throw FileException("Unable to open temporary customer file for writing.");
        for (int i = 0; i < count; ++i) {
            file << customers[i].customerId << '|' << customers[i].fullName << '|'
                 << customers[i].phone << '|' << customers[i].email << '|'
                 << customers[i].address << '\n';
        }
        file.flush();
        if (!file) { file.close(); std::filesystem::remove(temporary); return false; }
    }
    std::error_code error;
    std::filesystem::rename(temporary, customerFile, error);
    if (error) {
        // Windows does not replace an existing target with rename; preserve the
        // original as a backup until the replacement has completed.
        const std::string backup = customerFile + ".replace.bak";
        std::error_code backupError;
        if (std::filesystem::exists(customerFile)) {
            std::filesystem::copy_file(customerFile, backup,
                std::filesystem::copy_options::overwrite_existing, backupError);
            if (backupError) { std::filesystem::remove(temporary); return false; }
            std::filesystem::remove(customerFile, error);
        }
        error.clear();
        std::filesystem::rename(temporary, customerFile, error);
        if (error) {
            std::error_code restoreError;
            if (std::filesystem::exists(backup)) std::filesystem::copy_file(backup, customerFile,
                std::filesystem::copy_options::overwrite_existing, restoreError);
            std::filesystem::remove(temporary);
            return false;
        }
        std::filesystem::remove(backup, backupError);
    }
    return true;
}

int FileManager::loadCustomers(Customer customers[], int maxCount) const {
    std::ifstream file(customerFile);
    if (!file) return 0;

    int count = 0;
    std::string line;
    while (count < maxCount && std::getline(file, line)) {
        std::stringstream stream(line);
        std::string id, name, phone, email, address;
        if (std::getline(stream, id, '|') && std::getline(stream, name, '|') &&
            std::getline(stream, phone, '|') && std::getline(stream, email, '|') &&
            std::getline(stream, address)) {
            try {
                customers[count++] = Customer(std::stoi(id), name, phone, email, address);
            } catch (const std::exception&) {
                // Skip malformed customer records in this initial milestone.
            }
        }
    }
    return count;
}

bool FileManager::saveAccounts(BankAccount* accounts[], int count) const {
    const std::string temporary = accountFile + ".tmp";
    {
        std::ofstream file(temporary, std::ios::trunc);
        if (!file) throw FileException("Unable to open temporary account file for writing.");
        for (int i = 0; i < count; ++i) {
            if (accounts[i] != nullptr) {
                file << accounts[i]->getAccountType() << '|' << accounts[i]->getAccountNumber()
                     << '|' << accounts[i]->getOwnerCustomerId() << '|'
                     << std::setprecision(15) << accounts[i]->getBalance() << '|'
                     << static_cast<int>(accounts[i]->getStatus());
                if (const auto* student = dynamic_cast<const StudentAccount*>(accounts[i])) {
                    file << "|S|" << std::setprecision(15) << student->getWithdrawnToday()
                         << '|' << student->getLastWithdrawalDate();
                } else if (const auto* current = dynamic_cast<const CurrentAccount*>(accounts[i])) {
                    file << "|C|" << current->getLastFeeMonth();
                }
                file << '\n';
            }
        }
        file.flush();
        if (!file) { file.close(); std::filesystem::remove(temporary); return false; }
    }
    std::error_code error;
    std::filesystem::rename(temporary, accountFile, error);
    if (error) {
        const std::string backup = accountFile + ".replace.bak";
        std::error_code backupError;
        if (std::filesystem::exists(accountFile)) {
            std::filesystem::copy_file(accountFile, backup,
                std::filesystem::copy_options::overwrite_existing, backupError);
            if (backupError) { std::filesystem::remove(temporary); return false; }
            std::filesystem::remove(accountFile, error);
        }
        error.clear();
        std::filesystem::rename(temporary, accountFile, error);
        if (error) {
            std::error_code restoreError;
            if (std::filesystem::exists(backup)) std::filesystem::copy_file(backup, accountFile,
                std::filesystem::copy_options::overwrite_existing, restoreError);
            std::filesystem::remove(temporary);
            return false;
        }
        std::filesystem::remove(backup, backupError);
    }
    return true;
}

int FileManager::loadAccounts(BankAccount* accounts[], int maxCount) const {
    std::ifstream file(accountFile);
    if (!file) return 0;

    int count = 0;
    std::string line;
    while (count < maxCount && std::getline(file, line)) {
        std::stringstream stream(line);
        std::string type, number, ownerText, balanceText, statusText;
        if (!std::getline(stream, type, '|') || !std::getline(stream, number, '|') ||
            !std::getline(stream, ownerText, '|') || !std::getline(stream, balanceText, '|') ||
            !std::getline(stream, statusText, '|')) continue;

        try {
            const int ownerId = std::stoi(ownerText);
            const double balance = std::stod(balanceText);
            const int status = std::stoi(statusText);
            if (number.empty() || ownerId <= 0 || !std::isfinite(balance) || balance < 0.0 || status < 0 || status > 2) continue;

            BankAccount* account = nullptr;
            if (type == "Savings") account = new SavingsAccount(number, ownerId, balance);
            else if (type == "Current") account = new CurrentAccount(number, ownerId, balance);
            else if (type == "Student") account = new StudentAccount(number, ownerId, balance);
            if (account == nullptr || status == static_cast<int>(AccountStatus::CLOSED)) {
                delete account;
                continue;
            }
            if (status == static_cast<int>(AccountStatus::FROZEN)) account->freeze();
            std::string metadataType;
            if (std::getline(stream, metadataType, '|')) {
                if (auto* student = dynamic_cast<StudentAccount*>(account); student && metadataType == "S") {
                    std::string withdrawnText, dateText;
                    if (std::getline(stream, withdrawnText, '|') && std::getline(stream, dateText)) {
                        const double withdrawn = std::stod(withdrawnText);
                        if (std::isfinite(withdrawn) && withdrawn >= 0.0 && withdrawn <= 500.0)
                            student->restoreDailyLimit(withdrawn, dateText);
                    }
                } else if (auto* current = dynamic_cast<CurrentAccount*>(account); current && metadataType == "C") {
                    std::string monthText;
                    if (std::getline(stream, monthText)) current->restoreLastFeeMonth(monthText);
                }
            }
            accounts[count++] = account;
        } catch (const std::exception&) {
            // Ignore malformed records and continue loading valid accounts.
        }
    }
    return count;
}

bool FileManager::appendTransaction(const Transaction& transaction) const {
    std::ofstream file(transactionFile, std::ios::app);
    if (!file) throw FileException("Unable to open transaction file.");
    file << transaction.getReceipt() << '\n';
    file.flush();
    return static_cast<bool>(file);
}

bool FileManager::hasInterestPostedToday(const std::string& accountNumber) const {
    std::ifstream file(transactionFile);
    if (!file) return false;

    const std::time_t now = std::time(nullptr);
    const std::tm* localTime = std::localtime(&now);
    if (localTime == nullptr) return false;
    char todayBuffer[11] = {};
    if (std::strftime(todayBuffer, sizeof(todayBuffer), "%Y-%m-%d", localTime) == 0) return false;
    const std::string today(todayBuffer);

    std::string line;
    while (std::getline(file, line)) {
        std::stringstream fields(line);
        std::string id, type, amount, dateTime, accounts;
        if (!std::getline(fields, id, '|') || !std::getline(fields, type, '|') ||
            !std::getline(fields, amount, '|') || !std::getline(fields, dateTime, '|') ||
            !std::getline(fields, accounts, '|')) continue;

        const auto trim = [](std::string value) {
            const auto first = value.find_first_not_of(" \t");
            if (first == std::string::npos) return std::string();
            const auto last = value.find_last_not_of(" \t");
            return value.substr(first, last - first + 1);
        };
        if (trim(type) != "4" || trim(dateTime).substr(0, 10) != today) continue;
        const std::string expectedSuffix = "-> " + accountNumber;
        const std::string flow = trim(accounts);
        if (flow.size() >= expectedSuffix.size() &&
            flow.compare(flow.size() - expectedSuffix.size(), expectedSuffix.size(), expectedSuffix) == 0) {
            return true;
        }
    }
    return false;
}

void FileManager::listTransactions(const std::string& accountNumber) const {
    std::ifstream file(transactionFile);
    if (!file) {
        std::cout << "No transaction history is available yet.\n";
        return;
    }

    std::string line;
    bool found = false;
    std::cout << "\nTRANSACTION HISTORY FOR ACCOUNT " << accountNumber << "\n";
    std::cout << "------------------------------------------------------------\n";
    while (std::getline(file, line)) {
        // Receipts contain source and destination account numbers.
        if (line.find(accountNumber) != std::string::npos) {
            std::cout << line << '\n';
            found = true;
        }
    }
    if (!found) std::cout << "No transactions found for this account.\n";
}

bool FileManager::backupData() const {
    std::error_code error;
    if (std::filesystem::exists(customerFile)) {
        std::filesystem::copy_file(customerFile, customerFile + ".bak",
            std::filesystem::copy_options::overwrite_existing, error);
        if (error) return false;
    }

    error.clear();
    if (std::filesystem::exists(accountFile)) {
        std::filesystem::copy_file(accountFile, accountFile + ".bak",
            std::filesystem::copy_options::overwrite_existing, error);
        if (error) return false;
    }

    error.clear();
    if (std::filesystem::exists(transactionFile)) {
        std::filesystem::copy_file(transactionFile, transactionFile + ".bak",
            std::filesystem::copy_options::overwrite_existing, error);
        if (error) return false;
    }
    return true;
}


bool FileManager::exportAccountStatement(const std::string& accountNumber) const {
    if (accountNumber.empty()) return false;

    std::filesystem::path directory("data/statements");
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error) return false;

    // Account numbers are generated as digits; reject path separators and other characters.
    for (unsigned char ch : accountNumber) {
        if (!std::isdigit(ch)) return false;
    }

    const std::filesystem::path outputPath = directory / (accountNumber + ".txt");
    std::ifstream input(transactionFile);
    std::ofstream output(outputPath);
    if (!output) return false;

    output << "BANKCORE ACCOUNT STATEMENT\n"
           << "Account: " << accountNumber << "\n"
           << "============================================================\n";

    std::string line;
    int transactionCount = 0;
    while (input && std::getline(input, line)) {
        const std::string accountFlow = " | " + accountNumber + " ->";
        const std::string incomingFlow = "-> " + accountNumber + " |";
        if (line.find(accountFlow) != std::string::npos ||
            line.find(incomingFlow) != std::string::npos) {
            output << line << '\n';
            ++transactionCount;
        }
    }
    if (transactionCount == 0) output << "No transactions found.\n";
    output << "============================================================\n"
           << "Total transactions: " << transactionCount << "\n";
    return static_cast<bool>(output);
}
