# Budget Manager — C++17 Console App

A small, well-structured console application for personal budgeting and expense recording.
Data is persisted to plain-text CSV files so you can inspect or edit them with any text editor.

---

## Features

- Track account balance across income and expense transactions
- Assign transactions to categories (food, rent, entertainment …)
- Set per-category monthly budgets; get real-time warnings when a budget is exceeded
- Interactive paginated transaction listing with month/category filters
- Monthly summary: totals, per-category budget vs actual, top expenses
- Export any monthly summary to a text file
- Undo the last transaction
- Graceful handling of missing or malformed data files
- 43 built-in unit tests (`--run-tests`)

---

## Build

Requires **g++ ≥ 9** or **clang++ ≥ 10** with C++17 support.

```bash
# using the provided Makefile
make

# or manually
g++ -std=c++17 -O2 -Wall \
    main.cpp date.cpp transaction.cpp file_storage.cpp \
    category_manager.cpp budget_manager.cpp transaction_manager.cpp \
    account_manager.cpp report_generator.cpp app.cpp tests.cpp \
    -o budget
```

---

## Run

```bash
# Interactive mode
./budget

# Run all unit tests (exit code 0 = all pass)
./budget --run-tests
```

The app looks for its data files in the **current working directory**.
If a file is missing it is created automatically with sensible defaults.

---

## Data files

| File | Purpose |
|---|---|
| `balance.txt` | Single decimal number — current account balance |
| `categories.txt` | One category name per line |
| `budgets.txt` | CSV: `YYYY-MM,category,amount` |
| `transactions.txt` | CSV: `id,date,amount,type,category,note` |

All files are plain text and human-editable.
The app skips blank lines and malformed rows with a warning, so manually edited files
are safe to load.

### Example `transactions.txt`

```
1,2026-03-01,1500.00,income,salary,Monthly salary
2,2026-03-05,12.50,expense,food,Lunch at cafe
3,2026-03-10,85.00,expense,electronics,New headphones
```

Notes may contain commas — they are stored as the last (unbounded) field.

---

## Main menu

```
1) View balance
2) Add income
3) Record expense
4) List transactions     (filter by month / category / both)
5) Manage categories     (add / rename / delete)
6) Manage budgets        (set / remove / view per month)
7) Monthly summary       (totals, budget vs actual, top expenses)
8) Export monthly report (writes a .txt file)
9) Undo last transaction
0) Save & Exit
```

---

## Sample session

```
> 3
Record expense
Date (YYYY-MM-DD) [2026-03-10]: 2026-03-10
Amount: 12.50
  1) food
  2) rent
  ...
Enter number, name, or 'new': 1
Note (optional): Lunch at cafe
  Expense 12.50 on 2026-03-10 → 'food'  [Lunch at cafe]
Confirm? (y/n) [n]: y
  Saved. New balance: 1487.50
```

```
> 7
Monthly Summary
Month (YYYY-MM) [2026-03]:

Monthly Summary for 2026-03
--------------------------------------------------------
Total income   :    1500.00
Total expenses :     177.50
Net change     :   +1322.50
Current balance:    1500.00

By category:
  Category         |      Spent |     Budget | Status
  ------------------------------------------------------------
  electronics      |      85.00 |     (none) | (no budget)
  entertainment    |      30.00 |      50.00 | remaining 20.00
  food             |      12.50 |     200.00 | remaining 187.50
  rent             |       0.00 |     500.00 | remaining 500.00
  utilities        |      50.00 |     100.00 | remaining 50.00

Top 4 expense(s):
  1) 2026-03-10       85.00  electronics     New headphones
  ...
```

---

## Project structure

```
main.cpp               — entry point; --run-tests dispatch
date.h / date.cpp      — Date struct (parse, validate, compare)
transaction.h/.cpp     — Transaction struct (toCSV / fromCSV)
file_storage.h/.cpp    — atomic read/write for every data file
category_manager.*     — in-memory + persisted category list
budget_manager.*       — in-memory + persisted budget map
transaction_manager.*  — in-memory + persisted transaction list
account_manager.*      — in-memory + persisted account balance
report_generator.*     — MonthlySummary generation and formatting
app.h / app.cpp        — interactive console UI; coordinates all managers
tests.h / tests.cpp    — 43 unit tests for parsing and core logic
Makefile
README.md
balance.txt            — sample data
categories.txt
budgets.txt
transactions.txt
```

---

## Design notes

- **Separation of concerns**: each manager owns one file and one domain.
- **Save on change**: every mutating operation saves immediately so data is never lost on a crash.
- **Atomic writes**: data is written to a `.tmp` file then renamed, preventing corruption.
- **No external dependencies**: standard C++17 only (`<filesystem>`, `<optional>`, etc.).
- **Negative balance**: allowed only after explicit user confirmation.
- **Budget enforcement**: non-blocking — the app warns but never blocks a transaction.
