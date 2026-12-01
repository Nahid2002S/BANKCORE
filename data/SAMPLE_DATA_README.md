# BANKCORE Sample Dataset

This folder contains preloaded classroom demonstration data.

- `customers.txt`: 10 customer records (IDs 1001–1010).
- `accounts.txt`: 10 account records (4 Savings, 3 Current, 3 Student).
- `transactions.txt`: 10 sample transaction records (deposit, withdrawal, transfer-in/out, and interest examples).

All ten sample accounts are ACTIVE and linked to a valid customer. Current-account fee month and student-account daily tracking metadata are initialized for the current local date/month.

The transaction file is demonstration history. It is not a complete audited ledger of how every current account balance was originally produced. The application may append new transactions when you perform operations.

To restore the original sample dataset, copy these three files from the ZIP's `data/` folder back into your project's `data/` folder.
