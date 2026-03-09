/*
===========================================
     BANKING TRANSACTION SYSTEM
===========================================
*/

#include <iostream>
#include <fstream>
#include <iomanip>   // For formatting output
#include <vector>    // For dynamic arrays
#include <cstring>   // For string operations
#include <cstdlib>   

using namespace std;

const unsigned int PERM_WITHDRAW = 1;   // Binary: 0001 (bit 0)
const unsigned int PERM_DEPOSIT = 2;    // Binary: 0010 (bit 1)
const unsigned int PERM_TRANSFER = 4;   // Binary: 0100 (bit 2)
const unsigned int PERM_VIP = 8;        // Binary: 1000 (bit 3)

const unsigned int TRANS_DEPOSIT = 1;
const unsigned int TRANS_WITHDRAW = 2;
const unsigned int TRANS_TRANSFER = 3;
struct CompressedTransaction {
    
    static unsigned int encode(unsigned int type, unsigned int amount) {
        // Ensure amount fits in 28 bits (max ~268 million)
        amount = amount & 0x0FFFFFFF;  // Bitwise AND to mask 28 bits
        
        // Shift type left by 28 positions, then OR with amount
        return (type << 28) | amount;
    }
    
    // Decode: Extract type from compressed data
    // Shift right 28 positions to get the top 4 bits
    static unsigned int getType(unsigned int data) {
        return data >> 28;
    }
    
    // Decode: Extract amount from compressed data
    // AND with mask to get bottom 28 bits
    static unsigned int getAmount(unsigned int data) {
        return data & 0x0FFFFFFF;
    }
};

// ======================================
// BASE CLASS: ACCOUNT (Abstract Class)
// ======================================

class Account {
protected:
    // Account information
    int accountId;                              // Unique account number
    char name[100];                             // Account holder name (char array)
    double balance;                             // Current balance
    unsigned int permissions;                   // Permission flags (bitwise)
    
    // Transaction storage using VECTORS (dynamic arrays)
    // Vector automatically grows as we add elements - no fixed size needed!
    vector<double> transactions;                // Vector to store transaction amounts
    vector<unsigned int> compressedTransactions; // Vector for compressed data
    
    double overdraftLimit;                      // Maximum negative balance allowed

public:
    // Constructor: Initialize account with basic information
    Account(int id, const char* n, double bal, unsigned int perms) {
        accountId = id;
        
        // Copy name character by character using for loop
        int i;
        for (i = 0; n[i] != '\0' && i < 99; i++) {
            name[i] = n[i];
        }
        name[i] = '\0';  // Add null terminator
        
        balance = bal;
        permissions = perms;
        overdraftLimit = 0.0;
        
        // Vectors start empty - no need to initialize size!
        // transactions and compressedTransactions are already empty
    }
    
    // Virtual destructor (important for polymorphism)
    virtual ~Account() {
        // Vectors automatically clean up their memory!
        // No manual deletion needed
    }
    
    // ========================================================================
    // PURE VIRTUAL FUNCTIONS - Must be implemented by derived classes
    // ========================================================================
    
    virtual void deposit(double amount) = 0;
    virtual void withdraw(double amount) = 0;
    virtual void displayDetails() = 0;
    virtual const char* getAccountType() = 0;
    
    // ========================================================================
    // PERMISSION METHODS - Using Bitwise Operators
    // ========================================================================
    
    // Check if account has a specific permission
    // Uses bitwise AND operator
    // Example: If permissions = 7 (binary: 0111)
    //          and we check PERM_WITHDRAW = 1 (binary: 0001)
    //          Result: 0111 & 0001 = 0001 (non-zero, so true)
    bool hasPermission(unsigned int perm) {
        if ((permissions & perm) != 0) {
            return true;
        } else {
            return false;
        }
    }
    
    // Add a permission using bitwise OR
    // Example: permissions = 3 (binary: 0011)
    //          addPermission(PERM_TRANSFER) where PERM_TRANSFER = 4 (0100)
    //          Result: 0011 | 0100 = 0111
    void addPermission(unsigned int perm) {
        permissions = permissions | perm;  // Bitwise OR adds the permission
    }
    
    // Remove a permission using bitwise AND with NOT
    // Example: permissions = 7 (binary: 0111)
    //          removePermission(PERM_DEPOSIT) where PERM_DEPOSIT = 2 (0010)
    //          NOT of 0010 = 1101
    //          Result: 0111 & 1101 = 0101
    void removePermission(unsigned int perm) {
        permissions = permissions & (~perm);  // Bitwise AND with NOT
    }
    
    // ========================================================================
    // GETTER METHODS - To access private/protected data
    // ========================================================================
    
    int getAccountId() const { 
        return accountId; 
    }
    
    const char* getName() const { 
        return name; 
    }
    
    double getBalance() const { 
        return balance; 
    }
    
    unsigned int getPermissions() const { 
        return permissions; 
    }
    
    // Get size of transaction vector
    // .size() returns number of elements in vector
    int getTransactionCount() const {
        return transactions.size();
    }
    
    // Get transaction at specific index
    // Vectors use [] operator just like arrays
    double getTransaction(int index) const {
        if (index >= 0 && index < transactions.size()) {
            return transactions[index];
        } else {
            return 0.0;
        }
    }
    
    // Get size of compressed transaction vector
    int getCompressedCount() const {
        return compressedTransactions.size();
    }
    
    // Get compressed transaction at specific index
    unsigned int getCompressedTransaction(int index) const {
        if (index >= 0 && index < compressedTransactions.size()) {
            return compressedTransactions[index];
        } else {
            return 0;
        }
    }
    
    // ========================================================================
    // SETTER METHODS - To modify data (used when loading from file)
    // ========================================================================
    
    void setBalance(double bal) {
        balance = bal;
    }
    
    // Add transaction to vector
    // .push_back() adds element to end of vector
    // Vector automatically grows to accommodate new element!
    void addTransactionFromFile(double amount) {
        transactions.push_back(amount);  // Add to end of vector
    }
    
    // Add compressed transaction to vector
    void addCompressedTransactionFromFile(unsigned int compressed) {
        compressedTransactions.push_back(compressed);  // Add to end
    }
    
    // ========================================================================
    // DISPLAY METHODS
    // ========================================================================
    
    // Display permission flags in readable format
    void displayPermissions() {
        cout << "Permissions: ";
        
        // Check each permission bit using bitwise AND and if-else
        if ((permissions & PERM_WITHDRAW) != 0) {
            cout << "[WITHDRAW] ";
        }
        if ((permissions & PERM_DEPOSIT) != 0) {
            cout << "[DEPOSIT] ";
        }
        if ((permissions & PERM_TRANSFER) != 0) {
            cout << "[TRANSFER] ";
        }
        if ((permissions & PERM_VIP) != 0) {
            cout << "[VIP] ";
        }
        
        cout << endl;
    }
    
    // Display all transaction history
    void displayTransactionHistory() {
        cout << "\n--- Transaction History ---" << endl;
        
        // Check if vector is empty using .empty() method
        if (transactions.empty()) {
            cout << "No transactions yet." << endl;
            return;
        }
        
        // Loop through all transactions using for loop
        // We use .size() to get the number of elements
        for (int i = 0; i < transactions.size(); i++) {
            cout << fixed << setprecision(2);  // Format to 2 decimal places
            
            // Access vector elements using [] operator (just like array)
            if (transactions[i] > 0) {
                cout << "  +" << transactions[i] << " (Deposit)" << endl;
            } else {
                cout << "  " << transactions[i] << " (Withdrawal)" << endl;
            }
        }
    }
    
    // Display compressed transactions (demonstrates bit manipulation)
    void displayCompressedTransactions() {
        cout << "\n--- Compressed Transactions ---" << endl;
        
        if (compressedTransactions.empty()) {
            cout << "No compressed transactions." << endl;
            return;
        }
        
        // Loop through compressed transactions using for loop
        for (int i = 0; i < compressedTransactions.size(); i++) {
            // Decode the compressed data using bit operations
            unsigned int type = CompressedTransaction::getType(compressedTransactions[i]);
            unsigned int amount = CompressedTransaction::getAmount(compressedTransactions[i]);
            
            cout << "  Type: ";
            
            // Display transaction type using if-else
            if (type == TRANS_DEPOSIT) {
                cout << "DEPOSIT";
            } else if (type == TRANS_WITHDRAW) {
                cout << "WITHDRAW";
            } else if (type == TRANS_TRANSFER) {
                cout << "TRANSFER";
            }
            
            cout << ", Amount: " << amount << endl;
        }
    }
    
    // =====================================
    // MONTHLY SUMMARY - Using Arrays
    // =====================================
    
    // Calculate total transactions for each month
    // Still using regular array here for demonstration
    void calculateMonthlyTotals(double monthlyTotals[12]) {
        // Initialize all months to zero using for loop
        for (int i = 0; i < 12; i++) {
            monthlyTotals[i] = 0.0;
        }
        
        // Distribute transactions across months (simplified simulation)
        int month = 0;
        for (int i = 0; i < transactions.size(); i++) {
            monthlyTotals[month % 12] = monthlyTotals[month % 12] + transactions[i];
            month = month + 1;
        }
    }
    
    // ========================================================
    // TRANSFER METHOD - Transfer money to another account
    // ========================================================
    
    bool transferTo(Account* targetAccount, double amount) {
        // Check if source account has transfer permission
        if (!hasPermission(PERM_TRANSFER)) {
            cout << "ERROR: Transfer permission denied!" << endl;
            return false;
        }
        
        // Check if target account can receive deposits
        if (!targetAccount->hasPermission(PERM_DEPOSIT)) {
            cout << "ERROR: Target account cannot receive deposits!" << endl;
            return false;
        }
        
        // Check if sufficient balance (including overdraft)
        if (balance - amount < -overdraftLimit) {
            cout << "ERROR: Insufficient balance!" << endl;
            return false;
        }
        
        // Perform the transfer
        balance = balance - amount;
        
        // Add transaction to vector
        // Vector automatically grows - no size limit!
        transactions.push_back(-amount);  // Negative for withdrawal
        
        // Add compressed transaction to vector
        compressedTransactions.push_back(
            CompressedTransaction::encode(TRANS_TRANSFER, (unsigned int)amount)
        );
        
        // Deposit to target account
        targetAccount->deposit(amount);
        
        cout << "Transfer successful: $" << fixed << setprecision(2) << amount 
             << " to Account #" << targetAccount->getAccountId() << endl;
        
        return true;
    }
    
    void setOverdraftLimit(double limit) {
        overdraftLimit = limit;
    }
};

// ============================================================================
// DERIVED CLASS: SAVINGS ACCOUNT
// ============================================================================

/*
   SavingsAccount inherits from Account and adds interest rate functionality.
   It implements all pure virtual functions from the base class.
*/

class SavingsAccount : public Account {
private:
    double interestRate;  // Annual interest rate (e.g., 0.03 = 3%)

public:
    // Constructor: Call base class constructor and initialize interest rate
    SavingsAccount(int id, const char* n, double bal, unsigned int perms, double rate = 0.03) 
        : Account(id, n, bal, perms) {
        interestRate = rate;
    }
    
    // Implement deposit method (overriding pure virtual function)
    void deposit(double amount) {
        // Step 1: Check permission using bitwise AND
        if (!hasPermission(PERM_DEPOSIT)) {
            cout << "ERROR: Deposit permission denied!" << endl;
            return;
        }
        
        // Step 2: Validate amount
        if (amount <= 0) {
            cout << "ERROR: Invalid deposit amount!" << endl;
            return;
        }
        
        // Step 3: Update balance
        balance = balance + amount;
        
        // Step 4: Add transaction to vector
        // Vector automatically grows - we don't need to check size!
        transactions.push_back(amount);  // Positive for deposit
        
        // Step 5: Add compressed transaction to vector
        compressedTransactions.push_back(
            CompressedTransaction::encode(TRANS_DEPOSIT, (unsigned int)amount)
        );
        
        // Step 6: Display success message
        cout << "Deposit successful: $" << fixed << setprecision(2) << amount << endl;
        cout << "New balance: $" << balance << endl;
    }
    
    // Implement withdraw method
    void withdraw(double amount) {
        // Step 1: Check permission
        if (!hasPermission(PERM_WITHDRAW)) {
            cout << "ERROR: Withdrawal permission denied!" << endl;
            return;
        }
        
        // Step 2: Validate amount
        if (amount <= 0) {
            cout << "ERROR: Invalid withdrawal amount!" << endl;
            return;
        }
        
        // Step 3: Check sufficient balance (savings accounts don't allow overdraft)
        if (balance < amount) {
            cout << "ERROR: Insufficient balance!" << endl;
            return;
        }
        
        // Step 4: Update balance
        balance = balance - amount;
        
        // Step 5: Add transaction to vector
        transactions.push_back(-amount);  // Negative for withdrawal
        
        // Step 6: Add compressed transaction to vector
        compressedTransactions.push_back(
            CompressedTransaction::encode(TRANS_WITHDRAW, (unsigned int)amount)
        );
        
        // Step 7: Display success message
        cout << "Withdrawal successful: $" << fixed << setprecision(2) << amount << endl;
        cout << "New balance: $" << balance << endl;
    }
    
    // Return account type
    const char* getAccountType() {
        return "Savings";
    }
    
    // Display account details
    void displayDetails() {
        cout << "\n========== SAVINGS ACCOUNT ==========" << endl;
        cout << "Account ID: " << accountId << endl;
        cout << "Name: " << name << endl;
        cout << "Balance: $" << fixed << setprecision(2) << balance << endl;
        cout << "Interest Rate: " << (interestRate * 100) << "%" << endl;
        displayPermissions();
        cout << "=====================================" << endl;
    }
};

// ============================================================================
// DERIVED CLASS: CURRENT ACCOUNT
// ============================================================================

/*
   CurrentAccount inherits from Account and adds overdraft functionality.
   Current accounts allow negative balance up to overdraft limit.
*/

class CurrentAccount : public Account {
private:
    double minimumBalance;  // Minimum balance requirement

public:
    // Constructor
    CurrentAccount(int id, const char* n, double bal, unsigned int perms, double minBal = 1000.0) 
        : Account(id, n, bal, perms) {
        minimumBalance = minBal;
        overdraftLimit = 500.0;  // Current accounts have overdraft facility
    }
    
    // Implement deposit method
    void deposit(double amount) {
        // Check permission
        if (!hasPermission(PERM_DEPOSIT)) {
            cout << "ERROR: Deposit permission denied!" << endl;
            return;
        }
        
        // Validate amount
        if (amount <= 0) {
            cout << "ERROR: Invalid deposit amount!" << endl;
            return;
        }
        
        // Update balance
        balance = balance + amount;
        
        // Add to transactions vector
        transactions.push_back(amount);
        
        // Add to compressed transactions vector
        compressedTransactions.push_back(
            CompressedTransaction::encode(TRANS_DEPOSIT, (unsigned int)amount)
        );
        
        cout << "Deposit successful: $" << fixed << setprecision(2) << amount << endl;
        cout << "New balance: $" << balance << endl;
    }
    
    // Implement withdraw method (with overdraft support)
    void withdraw(double amount) {
        // Check permission
        if (!hasPermission(PERM_WITHDRAW)) {
            cout << "ERROR: Withdrawal permission denied!" << endl;
            return;
        }
        
        // Validate amount
        if (amount <= 0) {
            cout << "ERROR: Invalid withdrawal amount!" << endl;
            return;
        }
        
        // Check balance including overdraft limit
        if (balance - amount < -overdraftLimit) {
            cout << "ERROR: Insufficient balance (Overdraft limit: $" 
                 << overdraftLimit << ")!" << endl;
            return;
        }
        
        // Update balance
        balance = balance - amount;
        
        // Add to transactions vector
        transactions.push_back(-amount);
        
        // Add to compressed transactions vector
        compressedTransactions.push_back(
            CompressedTransaction::encode(TRANS_WITHDRAW, (unsigned int)amount)
        );
        
        cout << "Withdrawal successful: $" << fixed << setprecision(2) << amount << endl;
        cout << "New balance: $" << balance << endl;
        
        // Warn if account is in overdraft
        if (balance < 0) {
            cout << "WARNING: Account is in overdraft!" << endl;
        }
    }
    
    // Return account type
    const char* getAccountType() {
        return "Current";
    }
    
    // Display account details
    void displayDetails() {
        cout << "\n========== CURRENT ACCOUNT ==========" << endl;
        cout << "Account ID: " << accountId << endl;
        cout << "Name: " << name << endl;
        cout << "Balance: $" << fixed << setprecision(2) << balance << endl;
        cout << "Minimum Balance: $" << minimumBalance << endl;
        cout << "Overdraft Limit: $" << overdraftLimit << endl;
        displayPermissions();
        cout << "=====================================" << endl;
    }
};

// ============================================================================
// BANKING SYSTEM CLASS - Manages all accounts
// ============================================================================

/*
   This class manages all bank accounts using a VECTOR of pointers.
   Vector automatically grows as we add accounts - no fixed limit!
*/

class BankingSystem {
private:
    // VECTOR of pointers to Account objects
    // Vector grows automatically - no maximum account limit!
    vector<Account*> accounts;
    
    char filename[50];         // Name of file to save/load data

public:
    // Constructor: Initialize banking system
    BankingSystem(const char* file = "accounts.dat") {
        // Copy filename character by character using for loop
        int i;
        for (i = 0; file[i] != '\0' && i < 49; i++) {
            filename[i] = file[i];
        }
        filename[i] = '\0';
        
        // Vector starts empty - no need to initialize!
        // accounts vector is already empty
    }
    
    // Destructor: Clean up all dynamically allocated memory
    ~BankingSystem() {
        // Loop through all accounts in vector and delete them
        for (int i = 0; i < accounts.size(); i++) {
            if (accounts[i] != NULL) {
                delete accounts[i];  // Free memory
                accounts[i] = NULL;
            }
        }
        
        // Clear the vector
        accounts.clear();
    }
    
    // ========================================================================
    // CREATE ACCOUNT - Create a new account
    // ========================================================================
    
    void createAccount() {
        int id, type;
        char name[100];
        double initialBalance;
        unsigned int perms = 0;  // Start with no permissions
        
        cout << "\n--- Create New Account ---" << endl;
        
        // Get account ID
        cout << "Enter Account ID: ";
        cin >> id;
        cin.ignore(1000, '\n');  // Clear input buffer
        
        // Check if ID already exists using for loop
        // We iterate through the vector using .size()
        bool idExists = false;
        for (int i = 0; i < accounts.size(); i++) {
            if (accounts[i]->getAccountId() == id) {
                idExists = true;
                break;  // Exit loop early if found
            }
        }
        
        if (idExists) {
            cout << "ERROR: Account ID already exists!" << endl;
            return;
        }
        
        // Get account holder name
        cout << "Enter Account Holder Name: ";
        cin.getline(name, 100);
        
        // Get initial balance
        cout << "Enter Initial Balance: $";
        cin >> initialBalance;
        cin.ignore(1000, '\n');
        
        // Get account type
        cout << "\nSelect Account Type:" << endl;
        cout << "1. Savings Account" << endl;
        cout << "2. Current Account" << endl;
        cout << "Choice: ";
        cin >> type;
        cin.ignore(1000, '\n');
        
        // ====================================================================
        // SET PERMISSIONS USING BITWISE OR
        // ====================================================================
        
        cout << "\n--- Set Permissions ---" << endl;
        char choice;
        
        // Ask for withdraw permission
        cout << "Allow Withdrawals? (y/n): ";
        cin >> choice;
        cin.ignore(1000, '\n');
        if (choice == 'y' || choice == 'Y') {
            perms = perms | PERM_WITHDRAW;  // Bitwise OR to add permission
        }
        
        // Ask for deposit permission
        cout << "Allow Deposits? (y/n): ";
        cin >> choice;
        cin.ignore(1000, '\n');
        if (choice == 'y' || choice == 'Y') {
            perms = perms | PERM_DEPOSIT;  // Add deposit permission
        }
        
        // Ask for transfer permission
        cout << "Allow Transfers? (y/n): ";
        cin >> choice;
        cin.ignore(1000, '\n');
        if (choice == 'y' || choice == 'Y') {
            perms = perms | PERM_TRANSFER;  // Add transfer permission
        }
        
        // Ask for VIP status
        cout << "VIP Account? (y/n): ";
        cin >> choice;
        cin.ignore(1000, '\n');
        if (choice == 'y' || choice == 'Y') {
            perms = perms | PERM_VIP;  // Add VIP flag
        }
        
        // ====================================================================
        // CREATE ACCOUNT USING DYNAMIC MEMORY (new operator)
        // ====================================================================
        
        Account* newAccount = NULL;
        
        if (type == 1) {
            // Create Savings Account using new (dynamic memory allocation)
            newAccount = new SavingsAccount(id, name, initialBalance, perms);
        } else if (type == 2) {
            // Create Current Account using new
            newAccount = new CurrentAccount(id, name, initialBalance, perms);
        } else {
            cout << "Invalid account type!" << endl;
            return;
        }
        
        // Add to accounts VECTOR using push_back()
        // Vector automatically grows - no size limit!
        accounts.push_back(newAccount);
        
        cout << "\nAccount created successfully!" << endl;
        newAccount->displayDetails();
    }
    
    // ========================================================================
    // FIND ACCOUNT - Search for account by ID
    // ========================================================================
    
    Account* findAccount(int id) {
        // Linear search through accounts vector using for loop
        for (int i = 0; i < accounts.size(); i++) {
            if (accounts[i]->getAccountId() == id) {
                return accounts[i];  // Return pointer to found account
            }
        }
        return NULL;  // Return NULL if not found
    }
    
    // ========================================================================
    // DEPOSIT TO ACCOUNT
    // ========================================================================
    
    void depositToAccount() {
        int id;
        double amount;
        
        cout << "\n--- Deposit ---" << endl;
        cout << "Enter Account ID: ";
        cin >> id;
        cin.ignore(1000, '\n');
        
        // Find the account
        Account* acc = findAccount(id);
        if (acc == NULL) {
            cout << "Account not found!" << endl;
            return;
        }
        
        cout << "Enter amount to deposit: $";
        cin >> amount;
        cin.ignore(1000, '\n');
        
        // Call deposit method (polymorphism - correct method based on actual type)
        acc->deposit(amount);
    }
    
    // ========================================================================
    // WITHDRAW FROM ACCOUNT
    // ========================================================================
    
    void withdrawFromAccount() {
        int id;
        double amount;
        
        cout << "\n--- Withdraw ---" << endl;
        cout << "Enter Account ID: ";
        cin >> id;
        cin.ignore(1000, '\n');
        
        Account* acc = findAccount(id);
        if (acc == NULL) {
            cout << "Account not found!" << endl;
            return;
        }
        
        cout << "Enter amount to withdraw: $";
        cin >> amount;
        cin.ignore(1000, '\n');
        
        // Call withdraw method (polymorphism)
        acc->withdraw(amount);
    }
    
    // ========================================================================
    // TRANSFER BETWEEN ACCOUNTS
    // ========================================================================
    
    void transferBetweenAccounts() {
        int fromId, toId;
        double amount;
        
        cout << "\n--- Transfer ---" << endl;
        
        // Get source account
        cout << "Enter Source Account ID: ";
        cin >> fromId;
        cin.ignore(1000, '\n');
        
        Account* fromAcc = findAccount(fromId);
        if (fromAcc == NULL) {
            cout << "Source account not found!" << endl;
            return;
        }
        
        // Get destination account
        cout << "Enter Destination Account ID: ";
        cin >> toId;
        cin.ignore(1000, '\n');
        
        Account* toAcc = findAccount(toId);
        if (toAcc == NULL) {
            cout << "Destination account not found!" << endl;
            return;
        }
        
        // Get amount
        cout << "Enter amount to transfer: $";
        cin >> amount;
        cin.ignore(1000, '\n');
        
        // Perform transfer
        fromAcc->transferTo(toAcc, amount);
    }
    
    // ========================================================================
    // SHOW ACCOUNT DETAILS
    // ========================================================================
    
    void showAccountDetails() {
        int id;
        
        cout << "\n--- Account Details ---" << endl;
        cout << "Enter Account ID: ";
        cin >> id;
        cin.ignore(1000, '\n');
        
        Account* acc = findAccount(id);
        if (acc == NULL) {
            cout << "Account not found!" << endl;
            return;
        }
        
        // Display basic details
        acc->displayDetails();
        
        // Display transaction history
        acc->displayTransactionHistory();
        
        // ====================================================================
        // CALCULATE AND DISPLAY MONTHLY SUMMARY USING ARRAY
        // ====================================================================
        
        double monthlyTotals[12];  // Array for 12 months
        acc->calculateMonthlyTotals(monthlyTotals);
        
        cout << "\n--- Monthly Summary ---" << endl;
        
        // Loop through months and display non-zero totals using for loop
        for (int i = 0; i < 12; i++) {
            if (monthlyTotals[i] != 0) {
                cout << "Month " << (i + 1) << ": $" << fixed << setprecision(2) 
                     << monthlyTotals[i] << endl;
            }
        }
        
        // Display compressed transactions
        acc->displayCompressedTransactions();
    }
    
    // ========================================================================
    // LIST ALL ACCOUNTS
    // ========================================================================
    
    void listAllAccounts() {
        // Check if vector is empty using .empty()
        if (accounts.empty()) {
            cout << "\nNo accounts in the system." << endl;
            return;
        }
        
        cout << "\n========== ALL ACCOUNTS ==========" << endl;
        cout << left << setw(10) << "ID" << setw(20) << "Name" 
             << setw(15) << "Type" << setw(15) << "Balance" << endl;
        cout << "------------------------------------------------------------" << endl;
        
        // Loop through all accounts in vector using for loop
        // Use .size() to get number of accounts
        for (int i = 0; i < accounts.size(); i++) {
            cout << left << setw(10) << accounts[i]->getAccountId()
                 << setw(20) << accounts[i]->getName()
                 << setw(15) << accounts[i]->getAccountType()
                 << "$" << fixed << setprecision(2) << accounts[i]->getBalance() << endl;
        }
        
        cout << "===================================" << endl;
    }
    
    // ========================================================================
    // SAVE ALL ACCOUNTS TO FILE
    // ========================================================================
    
    /*
       File Format:
       ACCOUNT [Type]
       [ID] [Name] [Balance] [Permissions]
       TRANSACTIONS
       [transaction1]
       [transaction2]
       ...
       TRANS_END
       COMPRESSED
       [compressed1]
       [compressed2]
       ...
       COMP_END
       ACCOUNT_END
    */
    
    void saveAllToFile() {
        // Open file for writing
        ofstream outFile(filename);
        
        if (!outFile) {
            cout << "ERROR: Could not open file for writing!" << endl;
            return;
        }
        
        // Loop through all accounts in vector using for loop
        for (int i = 0; i < accounts.size(); i++) {
            Account* acc = accounts[i];
            
            // Write account header
            outFile << "ACCOUNT " << acc->getAccountType() << endl;
            
            // Write account data
            outFile << acc->getAccountId() << " "
                    << acc->getName() << " "
                    << acc->getBalance() << " "
                    << acc->getPermissions() << endl;
            
            // Write transactions from vector using for loop
            outFile << "TRANSACTIONS" << endl;
            int transCount = acc->getTransactionCount();
            for (int j = 0; j < transCount; j++) {
                outFile << acc->getTransaction(j) << endl;
            }
            outFile << "TRANS_END" << endl;
            
            // Write compressed transactions from vector using for loop
            outFile << "COMPRESSED" << endl;
            int compCount = acc->getCompressedCount();
            for (int j = 0; j < compCount; j++) {
                outFile << acc->getCompressedTransaction(j) << endl;
            }
            outFile << "COMP_END" << endl;
            
            outFile << "ACCOUNT_END" << endl;
        }
        
        outFile.close();
        
        cout << "\n✅ Successfully saved " << accounts.size() << " account(s) to file!" << endl;
        cout << "📁 File location: " << filename << endl;
    }
    
    // ========================================================================
    // LOAD ALL ACCOUNTS FROM FILE
    // ========================================================================
    
    void loadAllFromFile() {
        // Open file for reading
        ifstream inFile(filename);
        
        if (!inFile) {
            cout << "\n⚠️  No existing file found. Starting fresh." << endl;
            return;
        }
        
        // Clear existing accounts in vector using for loop
        for (int i = 0; i < accounts.size(); i++) {
            delete accounts[i];
            accounts[i] = NULL;
        }
        // Clear the vector completely
        accounts.clear();
        
        char line[256];
        int loadedCount = 0;
        
        // Read file line by line using while loop
        while (inFile.getline(line, 256)) {
            // Check if line starts with "ACCOUNT"
            if (line[0] == 'A' && line[1] == 'C' && line[2] == 'C') {
                // Extract account type
                char type[20];
                int typeIndex = 0;
                int lineIndex = 8;  // Skip "ACCOUNT "
                while (line[lineIndex] != '\0') {
                    type[typeIndex] = line[lineIndex];
                    typeIndex = typeIndex + 1;
                    lineIndex = lineIndex + 1;
                }
                type[typeIndex] = '\0';
                
                // Read account data line
                inFile.getline(line, 256);
                
                // Parse: ID Name Balance Permissions using simple loops
                int id;
                char name[100];
                double balance;
                unsigned int perms;
                
                int pos = 0;
                
                // Read ID
                char idStr[20];
                int idPos = 0;
                while (line[pos] != ' ' && line[pos] != '\0') {
                    idStr[idPos] = line[pos];
                    pos = pos + 1;
                    idPos = idPos + 1;
                }
                idStr[idPos] = '\0';
                id = atoi(idStr);  // Convert string to integer
                pos = pos + 1;  // Skip space
                
                // Read Name
                int namePos = 0;
                while (line[pos] != ' ' && line[pos] != '\0') {
                    name[namePos] = line[pos];
                    pos = pos + 1;
                    namePos = namePos + 1;
                }
                name[namePos] = '\0';
                pos = pos + 1;  // Skip space
                
                // Read Balance
                char balStr[50];
                int balPos = 0;
                while (line[pos] != ' ' && line[pos] != '\0') {
                    balStr[balPos] = line[pos];
                    pos = pos + 1;
                    balPos = balPos + 1;
                }
                balStr[balPos] = '\0';
                balance = atof(balStr);  // Convert string to double
                pos = pos + 1;  // Skip space
                
                // Read Permissions
                char permStr[20];
                int permPos = 0;
                while (line[pos] != '\0') {
                    permStr[permPos] = line[pos];
                    pos = pos + 1;
                    permPos = permPos + 1;
                }
                permStr[permPos] = '\0';
                perms = atoi(permStr);
                
                // Create account based on type
                Account* newAccount = NULL;
                
                // Compare type string using for loop
                bool isSavings = true;
                const char* savingsStr = "Savings";
                for (int k = 0; k < 7; k++) {
                    if (type[k] != savingsStr[k]) {
                        isSavings = false;
                        break;
                    }
                }
                
                if (isSavings) {
                    newAccount = new SavingsAccount(id, name, 0, perms);
                } else {
                    newAccount = new CurrentAccount(id, name, 0, perms);
                }
                
                if (newAccount != NULL) {
                    newAccount->setBalance(balance);
                    
                    // Read TRANSACTIONS header
                    inFile.getline(line, 256);
                    
                    // Read transaction history using while loop
                    // Add each transaction to the vector using push_back()
                    while (inFile.getline(line, 256)) {
                        // Check for end marker
                        if (line[0] == 'T' && line[1] == 'R' && line[2] == 'A' && 
                            line[3] == 'N' && line[4] == 'S' && line[5] == '_') {
                            break;
                        }
                        
                        // Convert and add transaction to vector
                        double transAmount = atof(line);
                        newAccount->addTransactionFromFile(transAmount);
                    }
                    
                    // Read COMPRESSED header
                    inFile.getline(line, 256);
                    
                    // Read compressed transactions using while loop
                    // Add each to the vector using push_back()
                    while (inFile.getline(line, 256)) {
                        // Check for end marker
                        if (line[0] == 'C' && line[1] == 'O' && line[2] == 'M' && 
                            line[3] == 'P' && line[4] == '_') {
                            break;
                        }
                        
                        // Convert and add compressed transaction to vector
                        unsigned int compressed = (unsigned int)atol(line);
                        newAccount->addCompressedTransactionFromFile(compressed);
                    }
                    
                    // Read ACCOUNT_END
                    inFile.getline(line, 256);
                    
                    // Add to accounts VECTOR using push_back()
                    // Vector automatically grows!
                    accounts.push_back(newAccount);
                    loadedCount = loadedCount + 1;
                }
            }
        }
        
        inFile.close();
        
        cout << "\n✅ Successfully loaded " << loadedCount << " account(s) from file!" << endl;
        cout << "📁 File location: " << filename << endl;
    }
    
    // ========================================================================
    // ADMIN MODE - Grant all permissions
    // ========================================================================
    
    void adminMode() {
        cout << "\n========== ADMIN MODE ==========" << endl;
        cout << "Admin mode activated. Full permissions granted." << endl;
        
        int id;
        cout << "Enter Account ID to modify: ";
        cin >> id;
        cin.ignore(1000, '\n');
        
        Account* acc = findAccount(id);
        if (acc == NULL) {
            cout << "Account not found!" << endl;
            return;
        }
        
        // Grant all permissions using bitwise OR
        // PERM_WITHDRAW | PERM_DEPOSIT | PERM_TRANSFER | PERM_VIP
        // = 1 | 2 | 4 | 8 = 15 (binary: 1111)
        acc->addPermission(PERM_WITHDRAW | PERM_DEPOSIT | PERM_TRANSFER | PERM_VIP);
        
        cout << "All permissions granted to Account #" << id << endl;
        acc->displayPermissions();
    }
    
    // ========================================================================
    // MAIN MENU - Run the banking system
    // ========================================================================
    
    void run() {
        int choice;
        
        cout << "\n========================================" << endl;
        cout << "   SECURE BANKING TRANSACTION SYSTEM" << endl;
        cout << "========================================" << endl;
        
        // Main program loop - continues until user exits (while loop)
        while (true) {
            cout << "\n--- MAIN MENU ---" << endl;
            cout << "1. Create Account" << endl;
            cout << "2. Deposit" << endl;
            cout << "3. Withdraw" << endl;
            cout << "4. Transfer" << endl;
            cout << "5. Show Account Details" << endl;
            cout << "6. List All Accounts" << endl;
            cout << "7. Save to File" << endl;
            cout << "8. Load from File" << endl;
            cout << "9. Admin Mode" << endl;
            cout << "0. Exit" << endl;
            cout << "Choice: ";
            
            cin >> choice;
            cin.ignore(1000, '\n');
            
            cout << endl;
            
            // Use if-else statements to handle menu choices
            if (choice == 1) {
                createAccount();
            } else if (choice == 2) {
                depositToAccount();
            } else if (choice == 3) {
                withdrawFromAccount();
            } else if (choice == 4) {
                transferBetweenAccounts();
            } else if (choice == 5) {
                showAccountDetails();
            } else if (choice == 6) {
                listAllAccounts();
            } else if (choice == 7) {
                saveAllToFile();
            } else if (choice == 8) {
                loadAllFromFile();
            } else if (choice == 9) {
                adminMode();
            } else if (choice == 0) {
                cout << "\nThank you for using our banking system!" << endl;
                break;  // Exit the while loop
            } else {
                cout << "Invalid choice! Please try again." << endl;
            }
            
            // Pause before showing menu again
            cout << "\nPress Enter to continue...";
            cin.ignore(1000, '\n');
        }
    }
};

// ============================================================================
// MAIN FUNCTION - Entry point of the program
// ============================================================================

int main() {
    // Create banking system object
    // Parameter: filename to save/load data
    BankingSystem bank("accounts.dat");
    
    // Run the banking system
    bank.run();
    
    return 0;  // Program ends successfully
}