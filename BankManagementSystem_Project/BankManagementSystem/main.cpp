
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <ctime>
#include <limits>
#include <algorithm>
#include <filesystem>

using namespace std;

// ------------------------------------------------------------
// Utility functions
// ------------------------------------------------------------

string currentDateTime() {
    time_t now = time(nullptr);
    tm* local = localtime(&now);
    stringstream ss;
    ss << put_time(local, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

string cleanField(string value) {
    // The text-file format uses | as a separator.
    // Remove it so that a customer's input cannot break a record.
    replace(value.begin(), value.end(), '|', '/');
    return value;
}

long long readMoneyPaise(const string& prompt) {
    while (true) {
        cout << prompt << " (Rs): ";
        double rupees;
        if (cin >> rupees && rupees > 0) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return static_cast<long long>(rupees * 100 + 0.5);
        }
        cout << "Please enter a valid amount greater than zero.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

int readInt(const string& prompt) {
    while (true) {
        cout << prompt;
        int value;
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "Please enter a valid number.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string readLine(const string& prompt) {
    cout << prompt;
    string value;
    getline(cin, value);
    return cleanField(value);
}

void printMoney(long long paise) {
    cout << "Rs " << fixed << setprecision(2) << (paise / 100.0);
}

// ------------------------------------------------------------
// Customer class: stores the personal details of an account
// ------------------------------------------------------------

class Customer {
private:
    string name;
    string phone;
    string address;

public:
    Customer() = default;

    Customer(const string& n, const string& p, const string& a)
        : name(n), phone(p), address(a) {}

    string getName() const { return name; }
    string getPhone() const { return phone; }
    string getAddress() const { return address; }

    void setPhone(const string& p) { phone = p; }
    void setAddress(const string& a) { address = a; }

    void display() const {
        cout << "Customer name : " << name << '\n';
        cout << "Phone number  : " << phone << '\n';
        cout << "Address       : " << address << '\n';
    }
};

// ------------------------------------------------------------
// Abstract Account class: demonstrates abstraction
// ------------------------------------------------------------

class Account {
protected:
    int accountNumber;
    Customer customer;
    string pin;
    long long balancePaise;
    bool active;

public:
    Account(int number, const Customer& c, const string& p,
            long long balance, bool isActive = true)
        : accountNumber(number), customer(c), pin(p),
          balancePaise(balance), active(isActive) {}

    virtual ~Account() = default;

    int getAccountNumber() const { return accountNumber; }
    long long getBalancePaise() const { return balancePaise; }
    string getName() const { return customer.getName(); }
    bool isActive() const { return active; }

    bool verifyPin(const string& enteredPin) const {
        return pin == enteredPin;
    }

    virtual string getType() const = 0;

    // Runtime polymorphism: each account type calculates interest differently.
    virtual double getAnnualInterestRate() const = 0;

    virtual bool canWithdraw(long long amount) const {
        return amount > 0 && amount <= balancePaise;
    }

    bool deposit(long long amount) {
        if (!active || amount <= 0) return false;
        balancePaise += amount;
        return true;
    }

    bool withdraw(long long amount) {
        if (!active || !canWithdraw(amount)) return false;
        balancePaise -= amount;
        return true;
    }

    long long calculateAnnualInterestPaise() const {
        return static_cast<long long>(balancePaise * getAnnualInterestRate() + 0.5);
    }

    void updatePhone(const string& phone) { customer.setPhone(phone); }
    void updateAddress(const string& address) { customer.setAddress(address); }
    void close() { active = false; }

    void displayDetails() const {
        cout << "\n---------- ACCOUNT DETAILS ----------\n";
        cout << "Account number : " << accountNumber << '\n';
        cout << "Account type   : " << getType() << '\n';
        customer.display();
        cout << "Balance        : ";
        printMoney(balancePaise);
        cout << "\nAccount status : " << (active ? "Active" : "Closed") << '\n';
        cout << "-------------------------------------\n";
    }

    // Save one account as a pipe-separated text record.
    virtual string toFileRecord() const {
        stringstream ss;
        ss << accountNumber << '|'
           << customer.getName() << '|'
           << customer.getPhone() << '|'
           << customer.getAddress() << '|'
           << pin << '|'
           << getType() << '|'
           << balancePaise << '|'
           << (active ? 1 : 0);
        return ss.str();
    }
};

// ------------------------------------------------------------
// Inheritance: SavingsAccount and CurrentAccount derive Account
// ------------------------------------------------------------

class SavingsAccount : public Account {
public:
    SavingsAccount(int number, const Customer& c, const string& p,
                   long long balance, bool active = true)
        : Account(number, c, p, balance, active) {}

    string getType() const override { return "SAVINGS"; }
    double getAnnualInterestRate() const override { return 0.04; } // Demo rate: 4%
};

class CurrentAccount : public Account {
public:
    CurrentAccount(int number, const Customer& c, const string& p,
                   long long balance, bool active = true)
        : Account(number, c, p, balance, active) {}

    string getType() const override { return "CURRENT"; }
    double getAnnualInterestRate() const override { return 0.01; } // Demo rate: 1%
};

// ------------------------------------------------------------
// Transaction class: represents one banking transaction
// ------------------------------------------------------------

class Transaction {
private:
    int transactionId;
    int accountNumber;
    string type;
    long long amountPaise;
    string dateTime;
    string note;

public:
    Transaction(int id, int account, const string& transactionType,
                long long amount, const string& description)
        : transactionId(id), accountNumber(account), type(transactionType),
          amountPaise(amount), dateTime(currentDateTime()), note(cleanField(description)) {}

    Transaction(int id, int account, const string& transactionType,
                long long amount, const string& date, const string& description)
        : transactionId(id), accountNumber(account), type(transactionType),
          amountPaise(amount), dateTime(date), note(description) {}

    int getAccountNumber() const { return accountNumber; }

    string toFileRecord() const {
        stringstream ss;
        ss << transactionId << '|' << accountNumber << '|' << type << '|'
           << amountPaise << '|' << dateTime << '|' << note;
        return ss.str();
    }

    void display() const {
        cout << left << setw(8) << transactionId
             << setw(13) << type
             << setw(14) << fixed << setprecision(2) << amountPaise / 100.0
             << dateTime << "  " << note << '\n';
    }
};

// ------------------------------------------------------------
// FileManager: all file handling is kept in one class
// ------------------------------------------------------------

class FileManager {
private:
    static const string ACCOUNT_FILE;
    static const string TRANSACTION_FILE;

public:
    static void prepareFolders() {
        filesystem::create_directories("data");
        if (!filesystem::exists(ACCOUNT_FILE)) {
            ofstream createFile(ACCOUNT_FILE);
        }
        if (!filesystem::exists(TRANSACTION_FILE)) {
            ofstream createFile(TRANSACTION_FILE);
        }
    }

    static vector<string> split(const string& line, char delimiter = '|') {
        vector<string> fields;
        string field;
        stringstream ss(line);
        while (getline(ss, field, delimiter)) fields.push_back(field);
        return fields;
    }

    static vector<vector<string>> readRecords(const string& filename) {
        vector<vector<string>> records;
        ifstream file(filename);
        string line;
        while (getline(file, line)) {
            if (!line.empty()) records.push_back(split(line));
        }
        return records;
    }

    static void saveAccounts(const map<int, unique_ptr<Account>>& accounts) {
        ofstream file(ACCOUNT_FILE);
        if (!file) {
            cerr << "Error: could not save account data.\n";
            return;
        }
        for (const auto& item : accounts) {
            file << item.second->toFileRecord() << '\n';
        }
    }

    static void appendTransaction(const Transaction& transaction) {
        ofstream file(TRANSACTION_FILE, ios::app);
        if (!file) {
            cerr << "Error: could not save transaction.\n";
            return;
        }
        file << transaction.toFileRecord() << '\n';
    }

    static vector<vector<string>> loadAccounts() {
        return readRecords(ACCOUNT_FILE);
    }

    static vector<vector<string>> loadTransactions() {
        return readRecords(TRANSACTION_FILE);
    }
};

const string FileManager::ACCOUNT_FILE = "data/accounts.txt";
const string FileManager::TRANSACTION_FILE = "data/transactions.txt";

// ------------------------------------------------------------
// Bank class: coordinates accounts, deposits, withdrawals, etc.
// ------------------------------------------------------------

class Bank {
private:
    map<int, unique_ptr<Account>> accounts;
    int nextAccountNumber = 100001;
    int nextTransactionId = 1;

    void recordTransaction(int account, const string& type,
                           long long amount, const string& note) {
        Transaction transaction(nextTransactionId++, account, type, amount, note);
        FileManager::appendTransaction(transaction);
    }

    Account* findAccount(int number) {
        auto it = accounts.find(number);
        if (it == accounts.end() || !it->second->isActive()) return nullptr;
        return it->second.get();
    }

public:
    Bank() { loadData(); }

    void loadData() {
        FileManager::prepareFolders();

        for (const auto& row : FileManager::loadAccounts()) {
            if (row.size() != 8) continue;
            try {
                int number = stoi(row[0]);
                Customer customer(row[1], row[2], row[3]);
                string pin = row[4];
                long long balance = stoll(row[6]);
                bool active = (row[7] == "1");

                if (row[5] == "SAVINGS") {
                    accounts[number] = make_unique<SavingsAccount>(
                        number, customer, pin, balance, active);
                } else if (row[5] == "CURRENT") {
                    accounts[number] = make_unique<CurrentAccount>(
                        number, customer, pin, balance, active);
                }
                nextAccountNumber = max(nextAccountNumber, number + 1);
            } catch (...) {
                // Ignore malformed records rather than stopping the application.
            }
        }

        for (const auto& row : FileManager::loadTransactions()) {
            if (!row.empty()) {
                try { nextTransactionId = max(nextTransactionId, stoi(row[0]) + 1); }
                catch (...) {}
            }
        }
    }

    void save() {
        FileManager::saveAccounts(accounts);
    }

    int createAccount() {
        cout << "\n========== CREATE BANK ACCOUNT ==========\n";
        string name = readLine("Customer name: ");
        string phone = readLine("Phone number: ");
        string address = readLine("Address: ");

        if (name.empty() || phone.empty() || address.empty()) {
            cout << "All customer details are required.\n";
            return -1;
        }

        string pin;
        while (true) {
            pin = readLine("Create a 4-digit PIN: ");
            if (pin.size() == 4 && all_of(pin.begin(), pin.end(), ::isdigit)) break;
            cout << "PIN must contain exactly 4 digits.\n";
        }

        cout << "Account type:\n1. Savings Account\n2. Current Account\n";
        int choice = readInt("Choose: ");
        if (choice != 1 && choice != 2) {
            cout << "Invalid account type.\n";
            return -1;
        }

        long long openingBalance = 0;
        cout << "Minimum opening balance is Rs 500 for this demo.\n";
        while (openingBalance < 50000) {
            openingBalance = readMoneyPaise("Opening deposit");
            if (openingBalance < 50000) cout << "Please deposit at least Rs 500.\n";
        }

        int number = nextAccountNumber++;
        Customer customer(name, phone, address);

        if (choice == 1) {
            accounts[number] = make_unique<SavingsAccount>(number, customer, pin, openingBalance);
        } else {
            accounts[number] = make_unique<CurrentAccount>(number, customer, pin, openingBalance);
        }

        save();
        recordTransaction(number, "OPENING", openingBalance, "Initial deposit");
        cout << "\nAccount created successfully!\nYour account number is: " << number
             << "\nPlease keep your account number and PIN safe.\n";
        return number;
    }

    Account* customerLogin() {
        cout << "\n========== CUSTOMER LOGIN ==========\n";
        int number = readInt("Account number: ");
        string pin = readLine("4-digit PIN: ");
        Account* account = findAccount(number);

        if (account && account->verifyPin(pin)) {
            cout << "Login successful. Welcome, " << account->getName() << "!\n";
            return account;
        }
        cout << "Invalid account number or PIN.\n";
        return nullptr;
    }

    void deposit(Account* account) {
        long long amount = readMoneyPaise("Enter deposit amount");
        if (account->deposit(amount)) {
            save();
            recordTransaction(account->getAccountNumber(), "DEPOSIT", amount, "Cash deposit");
            cout << "Deposit successful. New balance: ";
            printMoney(account->getBalancePaise());
            cout << '\n';
        } else cout << "Deposit could not be completed.\n";
    }

    void withdraw(Account* account) {
        long long amount = readMoneyPaise("Enter withdrawal amount");
        if (account->withdraw(amount)) {
            save();
            recordTransaction(account->getAccountNumber(), "WITHDRAW", amount, "Cash withdrawal");
            cout << "Withdrawal successful. New balance: ";
            printMoney(account->getBalancePaise());
            cout << '\n';
        } else {
            cout << "Insufficient balance or invalid withdrawal.\n";
        }
    }

    void transfer(Account* sender) {
        int receiverNumber = readInt("Receiver account number: ");
        Account* receiver = findAccount(receiverNumber);
        if (!receiver) {
            cout << "Receiver account not found or closed.\n";
            return;
        }
        if (receiverNumber == sender->getAccountNumber()) {
            cout << "You cannot transfer money to the same account.\n";
            return;
        }

        long long amount = readMoneyPaise("Enter transfer amount");
        if (!sender->canWithdraw(amount)) {
            cout << "Insufficient balance.\n";
            return;
        }

        // Validate both accounts before changing either balance.
        sender->withdraw(amount);
        receiver->deposit(amount);
        save();
        recordTransaction(sender->getAccountNumber(), "TRANSFER_OUT", amount,
                          "Transferred to account " + to_string(receiverNumber));
        recordTransaction(receiverNumber, "TRANSFER_IN", amount,
                          "Received from account " + to_string(sender->getAccountNumber()));

        cout << "Transfer successful.\n";
    }

    void showTransactions(int accountNumber) {
        cout << "\n---------------- MINI STATEMENT ----------------\n";
        cout << left << setw(8) << "ID" << setw(13) << "TYPE"
             << setw(14) << "AMOUNT(Rs)" << "DATE & TIME  DETAILS\n";
        vector<vector<string>> rows = FileManager::loadTransactions();
        vector<vector<string>> own;
        for (const auto& row : rows) {
            if (row.size() >= 6 && row[1] == to_string(accountNumber)) own.push_back(row);
        }

        if (own.empty()) {
            cout << "No transactions found.\n";
            return;
        }

        int start = max(0, static_cast<int>(own.size()) - 5);
        for (int i = start; i < static_cast<int>(own.size()); ++i) {
            try {
                cout << left << setw(8) << own[i][0]
                     << setw(13) << own[i][2]
                     << setw(14) << fixed << setprecision(2) << stoll(own[i][3]) / 100.0
                     << own[i][4] << "  " << own[i][5] << '\n';
            } catch (...) {}
        }
        cout << "------------------------------------------------\n";
    }

    void updateDetails(Account* account) {
        cout << "1. Update phone number\n2. Update address\n";
        int choice = readInt("Choose: ");
        if (choice == 1) {
            account->updatePhone(readLine("New phone number: "));
        } else if (choice == 2) {
            account->updateAddress(readLine("New address: "));
        } else {
            cout << "Invalid choice.\n";
            return;
        }
        save();
        cout << "Details updated successfully.\n";
    }

    void customerDashboard(Account* account) {
        int choice;
        do {
            cout << "\n========== CUSTOMER DASHBOARD ==========\n"
                 << "1. View account details\n"
                 << "2. Check balance\n"
                 << "3. Deposit money\n"
                 << "4. Withdraw money\n"
                 << "5. Transfer money\n"
                 << "6. Mini statement (last 5 transactions)\n"
                 << "7. Update customer details\n"
                 << "8. Calculate estimated annual interest\n"
                 << "9. Logout\n";
            choice = readInt("Choose an option: ");

            switch (choice) {
                case 1: account->displayDetails(); break;
                case 2:
                    cout << "Available balance: ";
                    printMoney(account->getBalancePaise());
                    cout << '\n';
                    break;
                case 3: deposit(account); break;
                case 4: withdraw(account); break;
                case 5: transfer(account); break;
                case 6: showTransactions(account->getAccountNumber()); break;
                case 7: updateDetails(account); break;
                case 8:
                    cout << "Estimated interest for one year at "
                         << account->getAnnualInterestRate() * 100 << "%: ";
                    printMoney(account->calculateAnnualInterestPaise());
                    cout << "\n(This is an estimate; it is not added to the balance.)\n";
                    break;
                case 9: cout << "Logged out successfully.\n"; break;
                default: cout << "Invalid option.\n";
            }
        } while (choice != 9);
    }

    bool adminLogin() {
        cout << "\n========== ADMIN LOGIN ==========\n";
        string username = readLine("Username: ");
        string password = readLine("Password: ");
        // Demo credentials only. Do not use hard-coded credentials in real systems.
        if (username == "admin" && password == "admin123") {
            cout << "Admin login successful.\n";
            return true;
        }
        cout << "Invalid admin credentials.\n";
        return false;
    }

    void adminPanel() {
        int choice;
        do {
            cout << "\n============== ADMIN PANEL ==============\n"
                 << "1. View all accounts\n"
                 << "2. Search account\n"
                 << "3. Close an account\n"
                 << "4. Save data\n"
                 << "5. Logout\n";
            choice = readInt("Choose an option: ");

            if (choice == 1) {
                cout << "\nACCOUNT NO.   TYPE       CUSTOMER                 BALANCE       STATUS\n";
                for (const auto& item : accounts) {
                    Account* a = item.second.get();
                    cout << left << setw(14) << a->getAccountNumber()
                         << setw(11) << a->getType()
                         << setw(25) << a->getName()
                         << setw(14) << fixed << setprecision(2)
                         << a->getBalancePaise() / 100.0
                         << (a->isActive() ? "Active" : "Closed") << '\n';
                }
            } else if (choice == 2) {
                int number = readInt("Enter account number: ");
                auto it = accounts.find(number);
                if (it == accounts.end()) cout << "Account not found.\n";
                else it->second->displayDetails();
            } else if (choice == 3) {
                int number = readInt("Account number to close: ");
                Account* account = findAccount(number);
                if (!account) {
                    cout << "Active account not found.\n";
                } else if (account->getBalancePaise() != 0) {
                    cout << "Account must have zero balance before closing.\n";
                } else {
                    account->close();
                    save();
                    cout << "Account closed successfully.\n";
                }
            } else if (choice == 4) {
                save();
                cout << "Account data saved.\n";
            } else if (choice == 5) {
                cout << "Admin logged out.\n";
            } else {
                cout << "Invalid option.\n";
            }
        } while (choice != 5);
    }
};

// ------------------------------------------------------------
// Main function: displays the main menu
// ------------------------------------------------------------

int main() {
    FileManager::prepareFolders();
    Bank bank;

    cout << "============================================\n";
    cout << "          BANK MANAGEMENT SYSTEM            \n";
    cout << "       C++ OOP + FILE HANDLING PROJECT      \n";
    cout << "============================================\n";

    int choice;
    do {
        cout << "\n=============== MAIN MENU ===============\n"
             << "1. Create new account\n"
             << "2. Customer login\n"
             << "3. Admin login\n"
             << "4. Exit\n";
        choice = readInt("Choose an option: ");

        switch (choice) {
            case 1:
                bank.createAccount();
                break;
            case 2: {
                Account* account = bank.customerLogin();
                if (account) bank.customerDashboard(account);
                break;
            }
            case 3:
                if (bank.adminLogin()) bank.adminPanel();
                break;
            case 4:
                bank.save();
                cout << "Thank you for using our Bank Management System.\n";
                break;
            default:
                cout << "Invalid option. Please try again.\n";
        }
    } while (choice != 4);

    return 0;
}
