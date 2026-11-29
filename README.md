# BANKCORE — Bank Account Manager

A C++17, terminal-based banking management project developed for Object-Oriented Programming II. The design follows the BANKCORE UML v7 and uses fixed-size arrays rather than `std::vector`.

## Project structure

```text
BANKCORE/
├── include/                 # Class declarations and shared types
│   ├── BankCore.h           # Convenience header for the complete project API
│   ├── BankSystemTypes.h
│   ├── BankException.h
│   ├── Transaction.h
│   ├── Customer.h
│   ├── BankAccount.h
│   ├── SavingsAccount.h
│   ├── CurrentAccount.h
│   ├── StudentAccount.h
│   ├── Authentication.h
│   ├── FileManager.h
│   └── BankManager.h
├── src/                     # Class implementations and application entry point
│   ├── Transaction.cpp
│   ├── Customer.cpp
│   ├── BankAccount.cpp
│   ├── SavingsAccount.cpp
│   ├── CurrentAccount.cpp
│   ├── StudentAccount.cpp
│   ├── Authentication.cpp
│   ├── FileManager.cpp
│   ├── BankManager.cpp
│   └── main.cpp
├── data/                    # Runtime data files are created here
├── README.md
└── .gitignore
```

## Requirements

- GCC with C++17 support (GCC 8+ recommended; a current MSYS2 UCRT64 GCC is suitable)
- Windows, Linux, or macOS terminal

## Build on Windows (PowerShell)

Run from the project root:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/*.cpp -o BankCore.exe
.\BankCore.exe
```

## Build on Linux / macOS

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/*.cpp -o BankCore
./BankCore
```

## Demo administrator login

- Username: `admin`
- Password: `admin123`

This is a classroom demonstration credential only. Passwords are not securely hashed in this initial version.

## Initial features

- Administrator login
- Customer registration, lookup by ID/phone/email, profile updates, and safe removal
- Savings, Current, and Student account creation
- Deposits, withdrawals, and transfers
- Customer/account listing, zero-balance account closure, and daily summary report
- Abstract `BankAccount` base class and derived account classes
- Virtual functions and runtime polymorphism
- Custom exception hierarchy
- Fixed-size arrays and explicit capacity limits
- Customer and polymorphic account persistence, including account status and ownership restoration

## Known limitations — important

This is an initial project milestone, not a completed banking application.

- Customer records are loaded from `data/customers.txt`.
- Customer-to-account links are rebuilt from the account records when the application starts. Account type, owner ID, balance, and ACTIVE/FROZEN status are restored.
- Existing account records with unknown types or malformed fields are skipped during loading.
- Transaction objects are kept in each account's in-memory fixed array, but central transaction-file integration is not yet connected to every banking operation.
- The StudentAccount currently uses a placeholder student ID (`STUDENT`).
- Authentication uses a demonstration plain-text password.
- Transfer rollback and persistence should receive further testing before final submission.

## Suggested next milestones

1. Connect successful deposits, withdrawals, and both sides of transfers to the central transaction log.
2. Improve transfer rollback so a failed transfer leaves balances and transaction histories unchanged.
3. Add stronger input validation and test malformed files, full arrays, and all account types.
4. Test account freezing/activation, closing, and reopening the application.

## OOP concepts demonstrated

- **Encapsulation:** class data is private or protected and accessed through methods.
- **Inheritance:** SavingsAccount, CurrentAccount, and StudentAccount derive from BankAccount.
- **Abstraction:** BankAccount is abstract and defines pure virtual operations.
- **Polymorphism:** BankAccount pointers call overridden derived-class functions.
- **Composition/ownership:** BankManager owns dynamically allocated account objects and deletes them in its destructor.


## UML Design (Day 1, Commit 1)

The project class design is documented in `UML/BANKCORE_UML_v7.puml`.
It records the planned classes, attributes, operations, inheritance, and
relationships for the final BANKCORE implementation. The C++ implementation
will be brought into alignment with this design in the following milestones.

To view the diagram, open the `.puml` file with a PlantUML-compatible editor
or VS Code PlantUML extension.

### Day 1 — Commit 2: UML-aligned account factory
- Added `BankManager::createAccount(...)` as the single factory for Savings, Current, and Student account objects.
- Updated `openAccount(...)` to use the factory instead of constructing each derived account inline.
- Kept the existing `bool` operation results so the current terminal interface remains compatible.


### Day 2 — Commit 1: Customer management and ownership
- Added customer contact getters and account-number membership checks.
- Added customer lookup by phone and email, with duplicate contact prevention during registration.
- Added customer profile updates with validation while preserving linked account numbers.
- Added safe customer removal; a customer cannot be removed while they own accounts.
- Added terminal menu actions for updating and removing customers.
- Account opening continues to link each new account number to its owner, and account closing removes that link.

### Day 2 — Commit 2: Account lifecycle and persistence
- Reconstruct Savings, Current, and Student account objects from `data/accounts.txt` on startup.
- Restore account status, customer ownership links, and the next account-number sequence.
- Reject orphan account records whose customer does not exist or cannot accept another account.
- Added the terminal menu option to close a zero-balance account and remove its ownership link.
- Verified C++17 compilation and a restart test covering account reconstruction, ownership restoration, and persisted balance updates.

### Transaction history

Successful deposits, withdrawals, and transfers are appended to `data/transactions.txt`.
Use menu option **13. Transaction history** and enter an account number to view its
recorded receipts. Transfers create separate outgoing and incoming records for the
source and destination accounts.


### Authentication update (today's Commit 1)
- Login state is tracked explicitly and logout clears the authenticated session.
- Five consecutive failed login attempts lock the in-memory authentication object.
- PIN verification and password changes require an authenticated session.
- Password changes require at least eight characters and cannot reuse the current password.
- The demo credentials remain `admin` / `admin123`; this is an educational console project, not production-grade authentication. Passwords are not cryptographically hashed or persisted in this milestone.

## Day 3 — Commit 2: Financial Input Validation

- Rejects non-finite values (NaN and infinity) for deposits, withdrawals, transfers, and opening balances.
- Validates account construction inputs.
- Prevents account-level transaction history overflow before changing balances.
- Keeps invalid financial operations from changing account balances.

Build with a C++17 compiler using the source files in `src/` and headers in `include/`.

## Day 3 — Commit 3: Reporting and data backup

- Expanded the daily report with active/frozen account counts and balances grouped by Savings, Current, and Student account types.
- Added menu option **14. Backup data files**.
- Backup now copies customer, account, and transaction records to `.bak` files in the `data/` directory.
- Existing `.txt` data files remain the active source of truth; backup files are recovery copies and are not loaded automatically.


## Account status controls (Commit 4)
- Menu option 15 freezes an ACTIVE account. Frozen accounts cannot deposit or withdraw.
- Menu option 16 reactivates a FROZEN account.
- Status changes are saved to the account data file and restored when the application restarts.
- The account list displays each account status.

### Account statement export

Use menu option **17. Export account statement** to create a plain-text statement for an existing account. Statements are saved under `data/statements/<account-number>.txt` and include matching deposit, withdrawal, and transfer records found in the transaction log.

## Day 3 — Commit 6: Savings interest posting

- Added an explicit savings-interest posting operation using the existing 3% rate.
- Interest is calculated only for ACTIVE savings accounts whose balance meets the configured minimum balance.
- Posted interest increases the account balance and creates an `INTEREST` transaction record in the central transaction log.
- Added menu option **18. Apply savings interest (3%)**.
- The operation is manually triggered by the administrator; each invocation applies another 3% to the then-current eligible balance. It is not an automatic monthly scheduler or a production banking interest engine.

## Day 3 — Commit 7: Balance inquiry and customer financial summary

- Added menu option **19. Account balance inquiry** to display an account's type, owner ID, status, and current balance.
- Added menu option **20. Customer financial summary** to show a customer's contact details, linked accounts, account statuses, per-account balances, and combined balance.
- Summary calculations use the customer's linked account numbers and verify ownership against the bank's account registry.
- These are read-only inquiry operations; they do not modify balances or transaction records.

## Final integration milestone — Commit 8

### Build on Windows (MSYS2 UCRT64 / PowerShell)

Run from the project root:

```powershell
.\scripts\build.ps1
.\BankCore.exe
```

If the MSYS2 compiler is not first on PATH, invoke it explicitly:

```powershell
$sources = @(Get-ChildItem -Path .\src -Filter *.cpp | Select-Object -ExpandProperty FullName)
& "C:\msys64\ucrt64\bin\g++.exe" -std=c++17 -Wall -Wextra -pedantic -Iinclude $sources -o BankCore.exe
```

### Automated integration test (Linux/macOS with Bash and GCC)

```bash
bash scripts/test.sh
```

The integration test uses an isolated temporary working directory and checks customer registration and duplicate-contact rejection, account opening, deposit/withdrawal, savings interest, freeze/activate behavior, transaction logging, statement export, backups, account/customer persistence after restart, and administrator login/logout.

### Final scope and limitations

- This is an educational, single-process terminal application, not production banking software.
- Demo administrator credentials are `admin` / `admin123`; credentials are not securely hashed or persisted. Do not use real passwords or personal financial data.
- Savings interest is a manually triggered 3% posting operation, not an automatic monthly interest scheduler.
- Account and customer records use simple delimiter-separated text files. The application skips malformed records, but this storage format is not encrypted or designed for concurrent access.
- The integration test covers the main supported workflows. Manual testing of the full interactive menu and the target Windows/MSYS2 environment is still recommended before submission.

### Final feature checklist

- Customer registration, lookup, profile update, and safe removal
- Savings, Current, and Student account creation and polymorphic account handling
- Deposit, withdrawal, transfer, transaction history, and account statements
- Customer/account persistence, ownership restoration, and data backups
- Authentication session, failed-login lockout, and logout
- Input validation and custom exception handling
- Account freeze/activation and zero-balance closure
- Daily report, savings-interest posting, balance inquiry, and customer financial summary
- UML v7 source diagram in `UML/BANKCORE_UML_v7.puml`
