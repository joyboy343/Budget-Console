# BudgetConsole — C++17 Personal Budget Manager

A console-based personal budgeting application written in C++17.

---

## Project Structure

```
BudgetConsole/
├── src/          All source code (.cpp and .h files)
├── data/         Sample starter data files
├── docs/         Full documentation and usage guide
├── build/        Compiled output (created automatically by make)
└── Makefile      Build script
```

---

## How to Build (MinGW / g++ on Windows)

```
make
```

The compiled executable appears at `build/budget.exe`.

---

## How to Run

1. Copy all files from the `data/` folder into the same folder as `build/budget.exe`  
   (the app looks for `balance.txt`, `categories.txt` etc. next to itself)
2. Run: `build\budget.exe`

Or from CLion: set Working Directory to the `data/` folder in Run → Edit Configurations.

---

## Run Unit Tests

```
make test
```

---

## Features

- Multiple named accounts
- PIN protection
- Income & expense tracking with categories
- Monthly budget limits per category
- Recurring transactions (auto-applied on startup)
- Keyword search across transactions
- Monthly summary with ASCII bar charts
- Export reports to text files
- Undo last transaction
