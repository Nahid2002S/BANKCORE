#include "BankCore.h"
#include <iostream>
#include <limits>
#include <string>
#include <cmath>


namespace ui {
constexpr const char* reset = "\033[0m";
constexpr const char* navy = "\033[38;5;25m";
constexpr const char* gold = "\033[38;5;220m";
constexpr const char* cyan = "\033[38;5;81m";
constexpr const char* green = "\033[38;5;82m";
constexpr const char* red = "\033[38;5;203m";
constexpr const char* muted = "\033[38;5;245m";
constexpr const char* white = "\033[97m";

void line() { std::cout << navy << "+------------------------------------------------------------------------------+" << reset << '\n'; }
void banner() {
    line();
    std::cout << navy << "|" << reset << " " << gold << "B A N K C O R E" << reset
              << "                                                " << muted << "ADMIN CONSOLE" << reset << "  " << navy << "|" << reset << '\n';
    std::cout << navy << "|" << reset << " " << white << "BANK ACCOUNT MANAGEMENT SYSTEM" << reset
              << "                              " << cyan << "C++17  |  v1.0" << reset << " " << navy << "|" << reset << '\n';
    line();
}
void heading(const std::string& text) {
    std::cout << '\n' << gold << "  " << text << reset << '\n'
              << muted << "  --------------------------------------------------------------------------" << reset << '\n';
}
void menuItem(const char* number, const char* label) {
    std::cout << "  " << cyan << number << reset << "  " << white << label << reset << '\n';
}
void menu() {
    heading("MAIN MENU");
    std::cout << "  " << gold << "CUSTOMERS" << reset << '\n';
    menuItem("01", "Register customer"); menuItem("02", "Find customer");
    menuItem("03", "List customers"); menuItem("04", "Update customer"); menuItem("05", "Remove customer");
    std::cout << "\n  " << gold << "ACCOUNTS" << reset << '\n';
    menuItem("06", "Open account"); menuItem("07", "List accounts"); menuItem("08", "Close account");
    menuItem("09", "Freeze account"); menuItem("10", "Activate account");
    std::cout << "\n  " << gold << "TRANSACTIONS" << reset << '\n';
    menuItem("11", "Deposit"); menuItem("12", "Withdraw"); menuItem("13", "Transfer");
    menuItem("14", "Transaction history"); menuItem("15", "Export account statement");
    std::cout << "\n  " << gold << "REPORTS & ADMIN" << reset << '\n';
    menuItem("16", "Daily report"); menuItem("17", "Backup data files");
    menuItem("18", "Apply savings interest (3%)"); menuItem("19", "Account balance inquiry");
    menuItem("20", "Customer financial summary");
    std::cout << "\n  " << red << "00" << reset << "  Exit / Logout\n";
    line();
    std::cout << "  " << gold << "Select an option  > " << reset;
}
void success(const std::string& message) { std::cout << green << "[SUCCESS] " << reset << message; }
void error(const std::string& message) { std::cout << red << "[!] " << reset << message; }
void info(const std::string& message) { std::cout << cyan << "[INFO] " << reset << message; }
}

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

        ui::banner();
        ui::info("Demo credentials: admin / admin123\n");

        std::string username;
        std::string password;
        ui::heading("SECURE ADMIN LOGIN");
        std::cout << "  Username  : ";
        std::cin >> username;
        std::cout << "  Password  : ";
        std::cin >> password;

        if (!admin.login(username, password)) {
            ui::error("Login failed. Attempts: " );
            std::cout << admin.getFailedAttempts() << "/5"
                      << (admin.isLocked() ? " — account locked." : "") << '\n';
            return 0;
        }
        ui::success("Login successful. Welcome to BANKCORE.\n");
        clearInputLine();

        int choice = -1;
        do {
            ui::menu();

            int selection = -1;
            if (!(std::cin >> selection)) {
                clearInputLine();
                ui::error("Please enter a valid menu number.\n");
                continue;
            }
            clearInputLine();

            // Sequential display numbers map to the original internal action IDs.
            static const int actionByMenuNumber[21] = {
                0, 1, 6, 7, 10, 11, 2, 8, 12, 15, 16,
                3, 4, 5, 13, 17, 9, 14, 18, 19, 20
            };
            if (selection == 0) choice = 0;
            else if (selection >= 1 && selection <= 20) choice = actionByMenuNumber[selection];
            else choice = -1;

            try {
                if (choice == 1) {
                    std::string name, phone, email, address;
                    std::cout << "Full name: "; std::getline(std::cin, name);
                    std::cout << "Phone: "; std::getline(std::cin, phone);
                    std::cout << "Email: "; std::getline(std::cin, email);
                    std::cout << "Address: "; std::getline(std::cin, address);

                    Customer* customer = bank.registerCustomer(name, phone, email, address);
                    if (customer != nullptr) {
                        ui::success("Customer created. ID: "); std::cout << ui::gold << customer->getCustomerId() << ui::reset << '\n';
                    } else {
                        ui::error("Customer capacity full.\n");
                    }
                } else if (choice == 2) {
                    int customerId, accountType;
                    double openingBalance;
                    if (!readInteger("Customer ID: ", customerId) ||
                        !readInteger("Type (1 Savings, 2 Current, 3 Student): ", accountType) ||
                        !readNumber("Opening balance: ", openingBalance)) continue;

                    if (bank.findCustomer(customerId) == nullptr) {
                        std::cout << "Customer ID " << customerId << " was not found. "
                                  << "Select option 7 to view valid customer IDs.\n";
                        continue;
                    }
                    if (accountType < 1 || accountType > 3) {
                        std::cout << "Invalid account type. Choose 1, 2, or 3.\n";
                        continue;
                    }
                    if (!bank.openAccount(customerId, accountType, openingBalance)) {
                        ui::error("Could not open account. Check customer account limit, bank capacity, and opening balance.\n");
                    }
                } else if (choice == 3 || choice == 4) {
                    std::string accountNumber;
                    double amount;
                    std::cout << "Account number: "; std::getline(std::cin, accountNumber);
                    if (!readNumber("Amount: ", amount)) continue;

                    const bool success = (choice == 3)
                        ? bank.deposit(accountNumber, amount)
                        : bank.withdraw(accountNumber, amount);
                    if (success) ui::success("Transaction completed.\n"); else ui::error("Transaction rejected.\n");
                } else if (choice == 5) {
                    std::string fromAccount, toAccount;
                    double amount;
                    std::cout << "From account: "; std::getline(std::cin, fromAccount);
                    std::cout << "To account: "; std::getline(std::cin, toAccount);
                    if (!readNumber("Amount: ", amount)) continue;

                    if (bank.transfer(fromAccount, toAccount, amount)) ui::success("Transfer completed.\n");
                    else ui::error("Transfer failed.\n");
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
                    ui::success("You have been logged out. Thank you for using BANKCORE.\n");
                } else {
                    ui::error("Invalid selection.\n");
                }
            } catch (const BankException& error) {
                ui::error(std::string("BANKCORE ERROR: ") + error.what() + "\n");
            } catch (const std::exception& error) {
                ui::error(std::string("SYSTEM ERROR: ") + error.what() + "\n");
            }
        } while (choice != 0);
    } catch (const std::exception& error) {
        std::cerr << "FATAL ERROR: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
