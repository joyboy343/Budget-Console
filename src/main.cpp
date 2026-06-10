#include "app.h"
#include "auth.h"
#include "tests.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static const std::string kAccountsFile = "accounts.txt";
static const std::string kAccountsDir  = "accounts";

// ── File helpers ──────────────────────────────────────────────────────────────

static std::vector<std::string> loadAccountNames() {
    std::vector<std::string> names;
    std::ifstream f(kAccountsFile);
    std::string line;
    while (std::getline(f, line)) {
        auto b = line.find_first_not_of(" \t\r\n");
        if (b != std::string::npos)
            names.push_back(line.substr(b, line.find_last_not_of(" \t\r\n") - b + 1));
    }
    return names;
}

static void saveAccountNames(const std::vector<std::string>& names) {
    std::ofstream f(kAccountsFile);
    for (const auto& n : names) f << n << '\n';
}

static std::string accountDir(const std::string& name) {
    return kAccountsDir + "/" + name;
}

static void ensureAccountDir(const std::string& name) {
    fs::create_directories(accountDir(name));
    auto touch = [&](const std::string& file, const std::string& content) {
        std::string path = accountDir(name) + "/" + file;
        if (!fs::exists(path)) { std::ofstream f(path); f << content; }
    };
    touch("balance.txt",      "0.00\n");
    touch("categories.txt",   "food\nrent\nentertainment\nutilities\nsalary\n");
    touch("budgets.txt",      "");
    touch("transactions.txt", "");
    touch("recurring.txt",    "");
    touch("goals.txt",        "");
}

// ── Account selection ─────────────────────────────────────────────────────────

static std::string selectAccount() {
    while (true) {
        auto names = loadAccountNames();

        std::cout << "\n  +----------------------------------------+\n"
                  << "  |           SELECT ACCOUNT               |\n"
                  << "  +----------------------------------------+\n";

        if (names.empty()) {
            std::cout << "  (no accounts yet)\n";
        } else {
            for (int i = 0; i < (int)names.size(); ++i)
                std::cout << "  " << (i + 1) << ") " << names[i] << "\n";
        }
        std::cout << "  " << (names.size() + 1) << ") Create new account\n\n"
                  << "  Choice: ";

        std::string inp;
        if (!std::getline(std::cin, inp)) std::exit(0);
        auto b = inp.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) continue;
        inp = inp.substr(b, inp.find_last_not_of(" \t\r\n") - b + 1);

        // Numeric selection
        try {
            int idx = std::stoi(inp);
            if (idx >= 1 && idx <= (int)names.size()) {
                ensureAccountDir(names[idx - 1]);
                return names[idx - 1];
            }
            if (idx == (int)names.size() + 1) goto create_new;
            std::cout << "  Out of range.\n"; continue;
        } catch (...) {}

        // Name typed directly
        for (const auto& n : names)
            if (n == inp) { ensureAccountDir(n); return n; }

        create_new:
        std::cout << "  Account name: ";
        std::string name;
        if (!std::getline(std::cin, name)) std::exit(0);
        b = name.find_first_not_of(" \t\r\n");
        if (b == std::string::npos) { std::cout << "  Name cannot be empty.\n"; continue; }
        name = name.substr(b, name.find_last_not_of(" \t\r\n") - b + 1);

        for (const auto& n : names)
            if (n == name) { std::cout << "  Already exists.\n"; ensureAccountDir(name); return name; }

        names.push_back(name);
        saveAccountNames(names);
        ensureAccountDir(name);
        std::cout << "  Account '" << name << "' created.\n";
        return name;
    }
}

// ── Entry point ───────────────────────────────────────────────────────────────

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--run-tests")
        return runTests() ? 0 : 1;

    // Title
    std::cout << "\n  +--------------------------------------------+\n"
              << "  |             BUDGET MANAGER                 |\n"
              << "  +--------------------------------------------+\n";

    while (true) {
        // Step 1: Choose account
        std::string name = selectAccount();
        std::string dir  = accountDir(name);

        // Step 2: PIN check for this specific account
        Auth auth(dir + "/pin.txt");
        if (!auth.isPinSet()) {
            std::cout << "\n  No PIN set for this account.\n";
            auth.setupPin();
        } else {
            if (!auth.authenticate()) {
                std::cout << "  Returning to account selection.\n";
                continue;  // back to account select, not full exit
            }
        }

        // Step 3: Run the app
        App app(dir, name, auth);
        if (!app.run()) break;  // false = exit, true = switch account
    }

    return 0;
}
