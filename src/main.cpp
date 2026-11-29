#include "BankCore.h"
#include <iostream>
#include <limits>
#include <string>
#include <cmath>

namespace {
void clearInputLine() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

bool readNumber(const std::string& prompt, double& value) {
    std::cout << prompt;
    if (std::cin >> value && std::isfinite(value)) {
        clearInputLine();
        return true;
    }
    clearInputLine();
    std::cout << "Invalid numeric input. Enter a finite number.\n";
    return false;
}

bool readInteger(const std::string& prompt, int& value) {
    std::cout << prompt;
    if (std::cin >> value) {
        clearInputLine();
        return true;
    }
    clearInputLine();
    std::cout << "Invalid integer input. Please try again.\n";
    return false;
}
}

int main() {
    try {
        BankManager bank;
        Authentication admin;

        std::cout << "============================================\n"
                  << "               BANKCORE TERMINAL            \n"
                  << "          BANK ACCOUNT MANAGEMENT SYSTEM    \n"
                  << "============================================\n"
                  << "Demo login: admin / admin123\n";

        std::string username;
        std::string password;
        std::cout << "Username: ";
        std::cin >> username;
        std::cout << "Password: ";
        std::cin >> password;

        if (!admin.login(username, password)) {
            std::cout << "Login failed. Attempts: " << admin.getFailedAttempts()
                      << "/5" << (admin.isLocked() ? " — account locked." : "") << '\n';
            return 0;
        }
        std::cout << "Login successful.\n";
        clearInputLine();

        int choice = -1;
        do {
            std::cout << "\n--------------- MAIN MENU -----------------\n"
                      << "1. Register customer\n2. Open account\n3. Deposit\n4. Withdraw\n"
                      << "5. Transfer\n6. Find customer\n7. List customers\n"
                      << "8. List accounts\n9. Daily report\n10. Update customer\n"
                      << "11. Remove customer\n12. Close account\n"
                      << "13. Transaction history\n14. Backup data files\n15. Freeze account\n16. Activate account\n17. Export account statement\n18. Apply savings interest (3%)\n19. Account balance inquiry\n20. Customer financial summary\n0. Exit\nSelect: ";

            if (!(std::cin >> choice)) {
                clearInputLine();
                std::cout << "Please enter a valid menu number.\n";
                continue;
            }
            clearInputLine();

            try {
                if (choice == 1) {
                    std::string name, phone, email, address;
                    std::cout << "Full name: "; std::getline(std::cin, name);
                    std::cout << "Phone: "; std::getline(std::cin, phone);
                    std::cout << "Email: "; std::getline(std::cin, email);
                    std::cout << "Address: "; std::getline(std::cin, address);

                    Customer* customer = bank.registerCustomer(name, phone, email, address);
                    if (customer != nullptr) {
                        std::cout << "Customer created. ID: " << customer->getCustomerId() << '\n';
                    } else {
                        std::cout << "Customer capacity full.\n";
                    }
                } else if (choice == 2) {
                    int customerId, accountType;
                    double openingBalance;
                    if (!readInteger("Customer ID: ", customerId) ||
                        !readInteger("Type (1 Savings, 2 Current, 3 Student): ", accountType) ||
                        !readNumber("Opening balance: ", openingBalance)) continue;

                    std::cout << (bank.openAccount(customerId, accountType, openingBalance)
                                  ? "Account opened.\n" : "Could not open account.\n");
                } else if (choice == 3 || choice == 4) {
                    std::string accountNumber;
                    double amount;
                    std::cout << "Account number: "; std::getline(std::cin, accountNumber);
                    if (!readNumber("Amount: ", amount)) continue;

                    const bool success = (choice == 3)
                        ? bank.deposit(accountNumber, amount)
                        : bank.withdraw(accountNumber, amount);
                    std::cout << (success ? "Transaction successful.\n" : "Transaction rejected.\n");
                } else if (choice == 5) {
                    std::string fromAccount, toAccount;
                    double amount;
                    std::cout << "From account: "; std::getline(std::cin, fromAccount);
                    std::cout << "To account: "; std::getline(std::cin, toAccount);
                    if (!readNumber("Amount: ", amount)) continue;

                    std::cout << (bank.transfer(fromAccount, toAccount, amount)
                                  ? "Transfer completed.\n" : "Transfer failed.\n");
                } else if (choice == 6) {
                    int customerId;
                    if (!readInteger("Customer ID: ", customerId)) continue;
                    Customer* customer = bank.findCustomer(customerId);
                    if (customer != nullptr) customer->viewAccounts();
                    else std::cout << "Customer not found.\n";
                } else if (choice == 7) {
                    bank.listCustomers();
                } else if (choice == 8) {
                    bank.listAccounts();
                } else if (choice == 9) {
                    bank.generateDailyReport();
                } else if (choice == 10) {
                    int customerId;
                    if (!readInteger("Customer ID to update: ", customerId)) continue;
                    std::string name, phone, email, address;
                    std::cout << "New full name: "; std::getline(std::cin, name);
                    std::cout << "New phone: "; std::getline(std::cin, phone);
                    std::cout << "New email: "; std::getline(std::cin, email);
                    std::cout << "New address: "; std::getline(std::cin, address);
                    std::cout << (bank.updateCustomer(customerId, name, phone, email, address)
                                  ? "Customer updated.\n" : "Update rejected. Check ID, fields, and duplicate contacts.\n");
                } else if (choice == 11) {
                    int customerId;
                    if (!readInteger("Customer ID to remove: ", customerId)) continue;
                    std::cout << (bank.removeCustomer(customerId)
                                  ? "Customer removed.\n"
                                  : "Removal rejected. Customer may not exist or still owns accounts.\n");
                } else if (choice == 12) {
                    std::string accountNumber;
                    std::cout << "Account number to close: ";
                    std::getline(std::cin, accountNumber);
                    std::cout << (bank.closeAccount(accountNumber)
                                  ? "Account closed successfully.\n"
                                  : "Cannot close account. Check the number and ensure balance is zero.\n");
                } else if (choice == 13) {
                    std::string accountNumber;
                    std::cout << "Account number: ";
                    std::getline(std::cin, accountNumber);
                    bank.showTransactionHistory(accountNumber);
                } else if (choice == 14) {
                    std::cout << (bank.backupData()
                                  ? "Backup completed. Files saved with .bak extensions.\n"
                                  : "Backup failed. Check data folder permissions.\n");
                } else if (choice == 18) {
                    const int updated = bank.applySavingsInterest();
                    std::cout << "Interest applied to " << updated << " eligible savings account(s).\n";
                } else if (choice == 17) {
                    std::string accountNumber;
                    std::cout << "Account number: ";
                    std::getline(std::cin, accountNumber);
                    std::cout << (bank.exportAccountStatement(accountNumber)
                        ? "Statement exported to data/statements/" + accountNumber + ".txt\n"
                        : "Statement export failed. Check account number and data folder permissions.\n");
                } else if (choice == 15 || choice == 16) {
                    std::string accountNumber;
                    std::cout << "Account number: ";
                    std::getline(std::cin, accountNumber);
                    const bool changed = (choice == 15)
                        ? bank.freezeAccount(accountNumber)
                        : bank.activateAccount(accountNumber);
                    std::cout << (changed
                        ? (choice == 15 ? "Account frozen successfully.\n" : "Account activated successfully.\n")
                        : "Status change rejected. Check account number and current status.\n");
                } else if (choice == 19) {
                    std::string accountNumber;
                    std::cout << "Account number: ";
                    std::getline(std::cin, accountNumber);
                    bank.showAccountBalance(accountNumber);
                } else if (choice == 20) {
                    int customerId;
                    if (!readInteger("Customer ID: ", customerId)) continue;
                    bank.showCustomerFinancialSummary(customerId);
                } else if (choice == 0) {
                    admin.logout();
                    std::cout << "You have been logged out. Thank you for using BANKCORE.\n";
                } else {
                    std::cout << "Invalid selection.\n";
                }
            } catch (const BankException& error) {
                std::cout << "BANKCORE ERROR: " << error.what() << '\n';
            } catch (const std::exception& error) {
                std::cout << "SYSTEM ERROR: " << error.what() << '\n';
            }
        } while (choice != 0);
    } catch (const std::exception& error) {
        std::cerr << "FATAL ERROR: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
