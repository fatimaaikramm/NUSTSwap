// NUSTSwap - CS110 Semester Project
// Team: Fatima Ikram (602085) and Mustabshirah Shahbaz (623607)
#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
using namespace std;
//Constants
const int MAX_WALLETS = 20;
const int MAX_RESOURCES = 50;
const int MAX_ITEMS = 50;
const int MAX_POOL = 20;        // mempool size
const int MAX_BLOCK_TX = 5;     // coinbase + 3 normal + 1 spare (used by attack demo)
const int TX_PER_BLOCK = 3;     // normal transactions mined in one block
const int MAX_IDS = 500;        // total transactions in one session
const int MAX_REJECTED = 100;
const int MAX_TEXT = 40;        // longest name / title typed by a user
const int START_BALANCE = 100;
const int LOW_FEE = 5;
const int HIGH_FEE = 15;
const int DIFFICULTY = 3;
const int REWARD = 10;
const unsigned int SEED_A = 602085;   // Fatima's roll number
const unsigned int SEED_B = 623607;   // Mustabshirah's roll number

const string SAVE_FILE = "nustswap_simple.txt";

const string GENESIS_DATA =
"NUSTSwap | Fatima Ikram (602085), Mustabshirah Shahbaz (623607) | "
"Connecting Students Through Trust and Knowledge.";

// ---------- Structures ----------
struct Wallet {
    string name;
    string address;
    int balance;
    int points;             // contribution points
};

struct Resource {
    string title;
    string type;
    string owner;
};

struct Item {
    string name;
    int owner;              // wallet index
    int price;
    string status;          // Available / Pending / Exchanged
};

struct Transaction {
    int id;
    string sender;          // wallet address or COINBASE
    string receiver;        // wallet address or BOARD
    int amount;
    int fee;
    long long timestamp;
    long long checksum;     // simple transaction-change check
    string status;          // pending / confirmed
    string note;
    int itemIndex;          // -1 if no item is involved
};

struct Block {
    int index;
    long long timestamp;
    string previousHash;
    string merkleRoot;
    string hash;
    int nonce;
    int difficulty;
    Transaction transactions[MAX_BLOCK_TX];
    int count;              // number of transactions in this block
    string data;            // used only by the genesis block
    Block* next;            // pointer to the next block
};

struct Blockchain {
    Block* genesis;
    Block* latest;
    int length;
    int difficulty;         // number of zeros the hash must start with
    int reward;             // mining reward
};

struct Mempool {
    Transaction list[MAX_POOL];
    int count;
};

// ---------- Global data ----------
Wallet wallets[MAX_WALLETS];
int walletCount = 0;
Resource resources[MAX_RESOURCES];
int resourceCount = 0;
Item items[MAX_ITEMS];
int itemCount = 0;
Mempool pool;
Blockchain chain;
string rejectedList[MAX_REJECTED];
int rejectedCount = 0;
int nextId = 1;

int totalAttempts = 0;
int totalFees = 0;
double totalMiningTime = 0;   // milliseconds
int timedBlocks = 0;          // blocks mined in this session

Block backupBlock;            // copy of a block before tampering
Block* tamperedBlock = NULL;
bool dataInvalid = false;     // true after loading a file that fails verification

// Input helpers

// Removes spaces, tabs and '\r' from both ends
string trim(string s) {
    while (s.length() > 0 && (s[0] == ' ' || s[0] == '\t' || s[0] == '\r')) s.erase(0, 1);
    while (s.length() > 0 && (s[s.length() - 1] == ' ' || s[s.length() - 1] == '\t' ||
        s[s.length() - 1] == '\r')) s.erase(s.length() - 1);
    return s;
}

// Shows a message and reads one full line
string readLine(string message) {
    string line = "";
    cout << message;
    getline(cin, line);
    return trim(line);
}

// Reads a whole number. Returns -1 if the input is not a valid number.
int readNumber(string message) {
    string line = readLine(message);
    if (!cin) return 0;       // input closed: treat as exit
    if (line.length() == 0 || line.length() > 6) return -1;
    int number = 0;
    for (int i = 0; i < (int)line.length(); i++) {
        if (line[i] < '0' || line[i] > '9') return -1;
        number = number * 10 + (line[i] - '0');
    }
    return number;
}

// Text must be non-empty, short, printable and must not contain '|'
bool validText(string s) {
    if (s.length() == 0 || (int)s.length() > MAX_TEXT) return false;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] < 32 || s[i] > 126 || s[i] == '|') return false;
    }
    return true;
}

// Keeps asking until the text is valid (returns "" only if input is closed)
string readText(string message) {
    while (true) {
        string s = readLine(message);
        if (!cin) return "";
        if (validText(s)) return s;
        cout << "Enter 1-" << MAX_TEXT << " normal characters, without '|'." << endl;
    }
}

// Lower-case copy, so that "ali" and "Ali" count as the same name
string lower(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = s[i] - 'A' + 'a';
    }
    return s;
}

// Saves the reason whenever something is rejected
void reject(string reason) {
    cout << "REJECTED: " << reason << endl;
    if (rejectedCount < MAX_REJECTED) {
        rejectedList[rejectedCount] = reason;
        rejectedCount++;
    }
}

// SwapHash

// Our custom hash: mixes every character with our roll numbers
unsigned int swapHashNumber(string text) {
    unsigned int h = SEED_A;
    for (int i = 0; i < (int)text.length(); i++) {
        h = h ^ (unsigned char)text[i];   // mix in the character
        h = h * 16777619;                 // spread the change
        h = h + SEED_B;
        h = h ^ (h >> 13);
    }
    // final mixing so that a small change affects all digits
    h = h ^ (h >> 16);
    h = h * 2246822507u;
    h = h ^ (h >> 13);
    h = h * 3266489909u;
    h = h ^ (h >> 16);
    return h;
}

// Converts the hash number into 8 hexadecimal characters
string swapHash(string text) {
    unsigned int number = swapHashNumber(text);
    string digits = "0123456789abcdef";
    string result = "00000000";
    for (int i = 7; i >= 0; i--) {
        result[i] = digits[number % 16];
        number = number / 16;
    }
    return result;
}

// Puts the important transaction fields into one string
string transactionData(Transaction t) {
    return to_string(t.id) + "|" + t.sender + "|" + t.receiver + "|" +
        to_string(t.amount) + "|" + to_string(t.fee) + "|" +
        to_string(t.timestamp) + "|" + t.note + "|" + to_string(t.itemIndex);
}

// Finds a wallet using its address. Returns -1 if not found.
int findWallet(string address) {
    for (int i = 0; i < walletCount; i++) {
        if (wallets[i].address == address) return i;
    }
    return -1;
}

// Creates a simple checksum from the transaction information.
// If the transaction information changes, the checksum should change too.
long long makeChecksum(Transaction t) {
    return swapHashNumber(transactionData(t));
}

// Checks whether the saved checksum still matches the transaction.
bool verifyChecksum(Transaction t) {
    // A transaction must belong to an existing student wallet.
    if (findWallet(t.sender) == -1) return false;
    return t.checksum == makeChecksum(t);
}

// Returns the student name for an address
string nameOf(string address) {
    int w = findWallet(address);
    if (w == -1) return address;   // COINBASE or BOARD
    return wallets[w].name;
}

// ---------- Wallets ----------

// Creates a wallet and gives it a simple unique address.
Wallet makeWallet(int i, string name) {
    Wallet w;
    w.name = name;
    w.address = "NS" + swapHash(name + to_string(i));
    w.balance = START_BALANCE;
    w.points = 0;
    return w;
}

// Creates a wallet for a student
void addWallet(string name) {
    if (walletCount >= MAX_WALLETS) { reject("Wallet list is full"); return; }
    if (!validText(name) || lower(name) == "coinbase" || lower(name) == "board") {
        reject("Invalid wallet name"); return;
    }
    for (int i = 0; i < walletCount; i++) {
        if (lower(wallets[i].name) == lower(name)) { reject(name + " already has a wallet"); return; }
    }
    wallets[walletCount] = makeWallet(walletCount, name);
    walletCount++;
    cout << "Wallet " << walletCount << " created for " << name
        << " | Address: " << wallets[walletCount - 1].address << endl;
}

void createWallet() {
    addWallet(readText("Enter student name: "));
}

void addSampleStudents() {
    addWallet("Ali");
    addWallet("Sara");
    addWallet("Hamza");
}

void displayWallets() {
    if (walletCount == 0) cout << "No wallets yet." << endl;
    for (int i = 0; i < walletCount; i++) {
        cout << i + 1 << ". " << wallets[i].name << " | Address: " << wallets[i].address
            << " | Balance: " << wallets[i].balance
            << " | Points: " << wallets[i].points << endl;
    }
}

// Asks for a wallet number and returns its index, or -1
int chooseWallet(string message) {
    int number = readNumber(message);
    if (number < 1 || number > walletCount) return -1;
    return number - 1;
}

// Mempool

// Balance minus the coins already promised in pending transactions
int availableBalance(int w) {
    int money = wallets[w].balance;
    for (int i = 0; i < pool.count; i++) {
        if (pool.list[i].sender == wallets[w].address) {
            money = money - pool.list[i].amount - pool.list[i].fee;
        }
    }
    return money;
}

// Builds, signs and stores one transaction in the mempool
bool addToPool(int sender, string receiver, int amount, int fee, string note, int itemIndex) {
    Transaction t;
    t.id = nextId;
    t.sender = wallets[sender].address;
    t.receiver = receiver;
    t.amount = amount;
    t.fee = fee;
    t.timestamp = time(0);
    t.note = note;
    t.itemIndex = itemIndex;
    t.status = "pending";
    t.checksum = makeChecksum(t);

    if (!verifyChecksum(t)) { reject("Transaction check failed"); return false; }

    pool.list[pool.count] = t;
    pool.count++;
    nextId++;
    cout << "Transaction " << t.id << " checked and added to mempool." << endl;
    return true;
}

// Checks if there is space for one more transaction
bool poolHasSpace() {
    return pool.count < MAX_POOL && nextId <= MAX_IDS;
}

// Returns 5 or 15, or -1 for a wrong choice
int chooseFee() {
    int choice = readNumber("Fee: 1) Low (5)  2) High (15): ");
    if (choice == 1) return LOW_FEE;
    if (choice == 2) return HIGH_FEE;
    return -1;
}

// Sends CampusCoins from one student to another
void createTransaction() {
    if (walletCount < 2) { cout << "Create at least two wallets first." << endl; return; }
    displayWallets();
    int s = chooseWallet("Sender number: ");
    int r = chooseWallet("Receiver number: ");
    if (s == -1 || r == -1) { reject("Sender or receiver does not exist"); return; }
    if (s == r) { reject("Self-transfer is not allowed"); return; }
    int amount = readNumber("Amount: ");
    if (amount <= 0) { reject("Amount must be a positive whole number"); return; }
    int fee = chooseFee();
    if (fee == -1) { reject("Invalid fee choice"); return; }
    if (amount + fee > availableBalance(s)) { reject("Insufficient balance"); return; }
    if (!poolHasSpace()) { reject("Mempool is full"); return; }
    addToPool(s, wallets[r].address, amount, fee, "Payment", -1);
}

void displayMempool() {
    cout << "Pending transactions: " << pool.count << "/" << MAX_POOL << endl;
    for (int i = 0; i < pool.count; i++) {
        Transaction t = pool.list[i];
        cout << "ID " << t.id << " | " << nameOf(t.sender) << " -> " << nameOf(t.receiver)
            << " | Amount " << t.amount << " | Fee " << t.fee << " | " << t.note << endl;
    }
}

// Resources and items

// Shares a resource after moderator approval
void addResource() {
    if (walletCount == 0) { cout << "Create a wallet first." << endl; return; }
    if (resourceCount >= MAX_RESOURCES || !poolHasSpace()) {
        cout << "No space right now." << endl; return;
    }
    displayWallets();
    int w = chooseWallet("Your wallet number: ");
    if (w == -1) { reject("Wallet not found"); return; }
    string title = readText("Title: ");
    int kind = readNumber("Type: 1) Notes  2) Past Paper  3) Quiz  4) Study Guide: ");
    if (title == "" || kind < 1 || kind > 4) { reject("Invalid title or type"); return; }
    string types[4] = { "Notes", "Past Paper", "Quiz", "Study Guide" };
    int decision = readNumber("Moderator: 1) Approve  2) Reject: ");
    if (decision != 1 && decision != 2) { cout << "Invalid choice. Nothing saved." << endl; return; }
    if (decision == 2) { reject("Moderator did not approve resource: " + title); return; }
    // record the approved upload in the mempool (no coins move)
    if (!addToPool(w, "BOARD", 0, 0, "Upload: " + title, -1)) return;
    resources[resourceCount].title = title;
    resources[resourceCount].type = types[kind - 1];
    resources[resourceCount].owner = wallets[w].name;
    resourceCount++;
    wallets[w].points = wallets[w].points + 10;
    cout << "Resource approved. +10 contribution points." << endl;
}

void displayResources() {
    if (resourceCount == 0) cout << "No resources yet." << endl;
    for (int i = 0; i < resourceCount; i++) {
        cout << i + 1 << ". " << resources[i].title << " [" << resources[i].type
            << "] shared by " << resources[i].owner << endl;
    }
}

void listItem() {
    if (walletCount == 0) { cout << "Create a wallet first." << endl; return; }
    if (itemCount >= MAX_ITEMS) { cout << "Item list is full." << endl; return; }
    displayWallets();
    int w = chooseWallet("Owner wallet number: ");
    if (w == -1) { reject("Wallet not found"); return; }
    string name = readText("Item name: ");
    int price = readNumber("Price in CampusCoins: ");
    if (name == "" || price <= 0) { reject("Invalid item name or price"); return; }
    items[itemCount].name = name;
    items[itemCount].owner = w;
    items[itemCount].price = price;
    items[itemCount].status = "Available";
    itemCount++;
    cout << "Item listed." << endl;
}

void displayItems() {
    if (itemCount == 0) cout << "No items yet." << endl;
    for (int i = 0; i < itemCount; i++) {
        cout << i + 1 << ". " << items[i].name << " | Owner: " << wallets[items[i].owner].name
            << " | Price: " << items[i].price << " | " << items[i].status << endl;
    }
}

// A student pays the owner to get a listed item
void exchangeItem() {
    displayItems();
    if (itemCount == 0) return;
    int number = readNumber("Item number: ");
    if (number < 1 || number > itemCount) { reject("Item does not exist"); return; }
    int i = number - 1;
    if (items[i].status != "Available") { reject("Item is not available"); return; }
    displayWallets();
    int buyer = chooseWallet("Buyer wallet number: ");
    if (buyer == -1) { reject("Buyer does not exist"); return; }
    if (buyer == items[i].owner) { reject("You already own this item"); return; }
    int fee = chooseFee();
    if (fee == -1) { reject("Invalid fee choice"); return; }
    if (items[i].price + fee > availableBalance(buyer)) { reject("Insufficient balance"); return; }
    if (!poolHasSpace()) { reject("Mempool is full"); return; }
    if (addToPool(buyer, wallets[items[i].owner].address, items[i].price, fee,
        "Item: " + items[i].name, i))
        items[i].status = "Pending";
}

// Blocks and mining

// Combines transaction hashes in pairs until one hash remains
string calculateMerkleRoot(Block* b) {
    if (b->count == 0) return swapHash(b->data);   // genesis block
    string hashes[MAX_BLOCK_TX];
    int n = b->count;
    for (int i = 0; i < n; i++) {
        hashes[i] = swapHash(transactionData(b->transactions[i]) +
            to_string(b->transactions[i].checksum));
    }
    while (n > 1) {
        int newCount = 0;
        for (int i = 0; i < n; i = i + 2) {
            int second = i + 1;
            if (second == n) second = i;   // odd number: pair the last hash with itself
            hashes[newCount] = swapHash(hashes[i] + hashes[second]);
            newCount++;
        }
        n = newCount;
    }
    return hashes[0];
}

// Hash of the block header
string calculateHash(Block* b) {
    return swapHash(to_string(b->index) + "|" + to_string(b->timestamp) + "|" +
        b->previousHash + "|" + b->merkleRoot + "|" +
        to_string(b->nonce) + "|" + to_string(b->difficulty) + "|" +
        to_string(b->count));
}

// Proof-of-Work rule: hash must start with 'difficulty' zeros
bool meetsDifficulty(string hash, int difficulty) {
    if ((int)hash.length() < difficulty) return false;
    for (int i = 0; i < difficulty; i++) {
        if (hash[i] != '0') return false;
    }
    return true;
}

// Tries nonce 0, 1, 2 ... and returns the number of attempts
int findNonce(Block* b) {
    b->nonce = 0;
    b->hash = calculateHash(b);
    while (!meetsDifficulty(b->hash, b->difficulty)) {
        b->nonce++;
        b->hash = calculateHash(b);
    }
    return b->nonce + 1;
}

// Creates the first block of the chain
void createGenesisBlock() {
    Block* b = new Block;
    b->index = 0;
    b->timestamp = time(0);
    b->previousHash = "0";
    b->difficulty = chain.difficulty;
    b->count = 0;
    b->data = GENESIS_DATA;
    b->next = NULL;
    b->merkleRoot = calculateMerkleRoot(b);
    findNonce(b);
    chain.genesis = b;
    chain.latest = b;
    chain.length = 1;
}

// Highest fee first (bubble sort; equal fees keep their order)
void sortMempoolByFee() {
    for (int i = 0; i < pool.count - 1; i++) {
        for (int j = 0; j < pool.count - 1 - i; j++) {
            if (pool.list[j].fee < pool.list[j + 1].fee) {
                Transaction temp = pool.list[j];
                pool.list[j] = pool.list[j + 1];
                pool.list[j + 1] = temp;
            }
        }
    }
}

// Mines one block from the mempool and adds it to the chain
void mineBlock() {
    if (tamperedBlock != NULL) { cout << "Restore the tampered block first." << endl; return; }
    if (pool.count == 0) { cout << "Mempool is empty." << endl; return; }
    displayWallets();
    int miner = chooseWallet("Miner wallet number: ");
    if (miner == -1) { reject("Miner wallet not found"); return; }

    sortMempoolByFee();

    Block* b = new Block;
    b->index = chain.length;
    b->timestamp = time(0);
    b->previousHash = chain.latest->hash;
    b->difficulty = chain.difficulty;
    b->data = "";
    b->next = NULL;
    b->count = 1;          // position 0 is kept for the coinbase

    int taken = 0;
    int fees = 0;
    while (taken < pool.count && b->count <= TX_PER_BLOCK) {
        Transaction t = pool.list[taken];
        t.status = "confirmed";
        b->transactions[b->count] = t;
        b->count++;
        fees = fees + t.fee;
        taken++;
    }

    // coinbase transaction: reward + fees for the miner
    Transaction c;
    c.id = nextId;
    nextId++;
    c.sender = "COINBASE";
    c.receiver = wallets[miner].address;
    c.amount = chain.reward + fees;
    c.fee = 0;
    c.timestamp = time(0);
    c.checksum = 0;
    c.status = "confirmed";
    c.note = "Mining reward";
    c.itemIndex = -1;
    b->transactions[0] = c;

    b->merkleRoot = calculateMerkleRoot(b);

    clock_t start = clock();
    int attempts = findNonce(b);
    double ms = (clock() - start) * 1000.0 / CLOCKS_PER_SEC;

    chain.latest->next = b;     // link with a pointer
    chain.latest = b;
    chain.length++;

    // now move the coins
    for (int i = 0; i < b->count; i++) {
        Transaction t = b->transactions[i];
        int s = findWallet(t.sender);
        int r = findWallet(t.receiver);
        if (s != -1) wallets[s].balance = wallets[s].balance - t.amount - t.fee;
        if (r != -1) wallets[r].balance = wallets[r].balance + t.amount;
        if (t.itemIndex != -1) {
            items[t.itemIndex].status = "Exchanged";
            items[t.itemIndex].owner = s;       // the buyer is the new owner
        }
    }

    // remove mined transactions from the mempool
    for (int i = taken; i < pool.count; i++) {
        pool.list[i - taken] = pool.list[i];
    }
    pool.count = pool.count - taken;

    totalAttempts = totalAttempts + attempts;
    totalMiningTime = totalMiningTime + ms;
    timedBlocks++;
    totalFees = totalFees + fees;

    cout << "Block " << b->index << " mined! Hash: " << b->hash << endl;
    cout << "Nonce: " << b->nonce << " | Attempts: " << attempts
        << " | Time: " << ms << " ms" << endl;
    cout << "Miner received " << c.amount << " CampusCoins." << endl;
}

// ---------- Chain explorer ----------

void displayBlockchain() {
    Block* current = chain.genesis;
    while (current != NULL) {
        cout << "Block " << current->index << " | Hash " << current->hash
            << " | Previous " << current->previousHash
            << " | Transactions " << current->count << endl;
        current = current->next;
    }
}

void printTransaction(Transaction t) {
    cout << "  ID " << t.id << " | " << nameOf(t.sender) << " -> " << nameOf(t.receiver)
        << " | Amount " << t.amount << " | Fee " << t.fee << " | " << t.status
        << " | " << t.note << " | Time " << t.timestamp
        << " | Checksum " << t.checksum << endl;
}

void displayBlockDetails() {
    int number = readNumber("Block index: ");
    Block* current = chain.genesis;
    while (current != NULL && current->index != number) {
        current = current->next;
    }
    if (current == NULL) { cout << "Block not found." << endl; return; }
    cout << "Index: " << current->index << "\nTimestamp: " << current->timestamp
        << "\nPrevious hash: " << current->previousHash
        << "\nMerkle root: " << current->merkleRoot
        << "\nNonce: " << current->nonce << "\nDifficulty: " << current->difficulty
        << "\nHash: " << current->hash << "\nTransactions: " << current->count << endl;
    if (current->index == 0) cout << "Data: " << current->data << endl;
    for (int i = 0; i < current->count; i++) {
        printTransaction(current->transactions[i]);
    }
}

void displayHistory() {
    cout << "--- Confirmed ---" << endl;
    Block* current = chain.genesis;
    while (current != NULL) {
        for (int i = 0; i < current->count; i++) {
            printTransaction(current->transactions[i]);
        }
        current = current->next;
    }
    cout << "--- Pending ---" << endl;
    for (int i = 0; i < pool.count; i++) printTransaction(pool.list[i]);
    cout << "--- Rejected ---" << endl;
    for (int i = 0; i < rejectedCount; i++) cout << "  " << rejectedList[i] << endl;
}

// Verification
 // Note: this checksum helps detect accidental/visible changes in this demo.
 // It is not encryption or a secure digital signature.

// Prints where and why the chain failed
bool fail(int index, string reason) {
    cout << "CHAIN INVALID at block " << index << ": " << reason << endl;
    return false;
}

bool badData(string reason) {
    cout << "DATA INVALID: " << reason << endl;
    return false;
}

// Walks the chain and checks every rule
bool verifyBlockchain() {
    int balance[MAX_WALLETS];          // balances rebuilt from the start
    for (int i = 0; i < walletCount; i++) balance[i] = START_BALANCE;
    bool used[MAX_IDS + MAX_IDS] = { false };   // transaction IDs already seen
    int bought[MAX_ITEMS] = { 0 };              // times each item was paid for

    Block* current = chain.genesis;
    Block* previous = NULL;
    int n = 0;                         // expected block index
    while (current != NULL) {
        if (current->index != n) return fail(n, "Block index is out of order");
        // (a) stored hash must match the recalculated hash
        if (calculateHash(current) != current->hash) return fail(n, "Block hash does not match");
        // (b) previous-hash link
        string expected = (previous == NULL) ? "0" : previous->hash;
        if (current->previousHash != expected) return fail(n, "Previous-hash link is broken");
        // (c) proof-of-work
        if (current->difficulty != chain.difficulty ||
            !meetsDifficulty(current->hash, chain.difficulty))
            return fail(n, "Proof-of-Work condition not met");
        // (d) Merkle root
        if (calculateMerkleRoot(current) != current->merkleRoot)
            return fail(n, "Merkle root does not match (transaction changed)");
        if (n == 0 && (current->count != 0 || current->data != GENESIS_DATA))
            return fail(n, "Genesis block was changed");
        if (n > 0 && current->count < 2) return fail(n, "Block has missing transactions");

        int fees = 0;
        for (int i = 0; i < current->count; i++) {
            Transaction t = current->transactions[i];
            // (f) the same transaction cannot appear twice
            if (t.id < 1 || t.id >= MAX_IDS + MAX_IDS) return fail(n, "Invalid transaction ID");
            if (used[t.id]) return fail(n, "Double-spend: transaction " + to_string(t.id) + " repeated");
            used[t.id] = true;
            // status is not part of the hash, so it is checked here
            if (t.status != "confirmed") return fail(n, "Wrong transaction status");

            int r = findWallet(t.receiver);
            if (i > 0) {
                // (e) transaction checksum
                if (!verifyChecksum(t))
                    return fail(n, "Transaction data was changed for ID " + to_string(t.id));
                int s = findWallet(t.sender);
                if (t.amount < 0 || t.fee < 0) return fail(n, "Negative amount or fee");
                balance[s] = balance[s] - t.amount - t.fee;
                // (f) no negative balance
                if (balance[s] < 0) return fail(n, "Negative balance for " + wallets[s].name);
                fees = fees + t.fee;
                if (t.itemIndex != -1) {
                    if (t.itemIndex < 0 || t.itemIndex >= itemCount || ++bought[t.itemIndex] > 1)
                        return fail(n, "Item does not exist or was sold twice");
                    if (items[t.itemIndex].owner != s || items[t.itemIndex].status != "Exchanged" ||
                        items[t.itemIndex].price != t.amount)
                        return fail(n, "Item record does not match transaction");
                }
            }
            if (r != -1) balance[r] = balance[r] + t.amount;
        }
        if (current->count > 0) {
            Transaction c = current->transactions[0];
            if (c.sender != "COINBASE" || findWallet(c.receiver) == -1 || c.fee != 0 ||
                c.checksum != 0 || c.itemIndex != -1 || c.amount != chain.reward + fees)
                return fail(n, "Wrong coinbase reward");
        }
        previous = current;
        current = current->next;
        n++;
    }

    // stored balances must equal the balances rebuilt from the chain
    for (int i = 0; i < walletCount; i++) {
        if (balance[i] != wallets[i].balance)
            return badData("Stored balance of " + wallets[i].name + " does not match the chain");
    }

    // pending transactions
    for (int i = 0; i < pool.count; i++) {
        Transaction t = pool.list[i];
        int s = findWallet(t.sender);
        if (t.id < 1 || t.id >= nextId || used[t.id]) return badData("Repeated or invalid pending ID");
        used[t.id] = true;
        if (s == -1 || !verifyChecksum(t) || t.status != "pending")
            return badData("Pending transaction " + to_string(t.id) + " was changed");
        if (t.amount < 0 || t.fee < 0) return badData("Negative pending amount");
        balance[s] = balance[s] - t.amount - t.fee;
        if (balance[s] < 0) return badData("Pending overspend by " + wallets[s].name);
        if (t.itemIndex != -1) {
            if (t.itemIndex < 0 || t.itemIndex >= itemCount || ++bought[t.itemIndex] > 1)
                return badData("Pending item is invalid");
            if (items[t.itemIndex].status != "Pending" || items[t.itemIndex].price != t.amount ||
                wallets[items[t.itemIndex].owner].address != t.receiver)
                return badData("Pending item record does not match");
        }
    }

    // item status and contribution points
    for (int i = 0; i < itemCount; i++) {
        bool available = items[i].status == "Available";
        if (available == (bought[i] == 1)) return badData("Status of item " + items[i].name);
    }
    for (int i = 0; i < walletCount; i++) {
        int uploads = 0;
        for (int j = 0; j < resourceCount; j++) {
            if (resources[j].owner == wallets[i].name) uploads++;
        }
        if (wallets[i].points != uploads * 10) return badData("Points of " + wallets[i].name);
    }

    cout << "CHAIN VALID: all checks passed." << endl;
    return true;
}

// ---------- Tamper demonstration ----------

// Deliberately attacks block 1 (a backup is kept)
void tamperDemo() {
    if (tamperedBlock != NULL) { cout << "Restore the old attack first." << endl; return; }
    if (chain.length < 2) { cout << "Mine at least one block first." << endl; return; }
    cout << "1. Change an amount (Merkle root check)\n"
        << "2. Change amount and re-mine (transaction checksum check)\n"
        << "3. Change nonce only (hash check)\n"
        << "4. Change time without mining (Proof-of-Work check)\n"
        << "5. Change time and re-mine (link check, needs 2 mined blocks)\n"
        << "6. Repeat a transaction and re-mine (double-spend check)\n"
        << "7. Change amount, update checksum and re-mine (negative balance check)" << endl;
    int choice = readNumber("Attack: ");
    if (choice < 1 || choice > 7) { cout << "Invalid choice." << endl; return; }
    Block* b = chain.genesis->next;
    if (choice == 5 && b->next == NULL) { cout << "Mine one more block first." << endl; return; }

    backupBlock = *b;
    tamperedBlock = b;

    if (choice == 1) {
        b->transactions[1].amount += 50;
    }
    else if (choice == 2) {
        b->transactions[1].amount += 50;
        b->merkleRoot = calculateMerkleRoot(b);
        findNonce(b);
    }
    else if (choice == 3) {
        b->nonce++;
    }
    else if (choice == 4) {
        b->timestamp++;
        b->hash = calculateHash(b);
        while (meetsDifficulty(b->hash, b->difficulty)) {  // make sure PoW really fails
            b->timestamp++;
            b->hash = calculateHash(b);
        }
    }
    else if (choice == 5) {
        b->timestamp++;
        findNonce(b);
    }
    else if (choice == 6) {
        b->transactions[b->count] = b->transactions[1];
        b->count++;
        b->merkleRoot = calculateMerkleRoot(b);
        findNonce(b);
    }
    else {
        b->transactions[1].amount = 100000;
        b->transactions[1].checksum = makeChecksum(b->transactions[1]);
        b->merkleRoot = calculateMerkleRoot(b);
        findNonce(b);
    }
    cout << "Block 1 has been tampered with. Running verification..." << endl;
    verifyBlockchain();
}

void restoreBlock() {
    if (tamperedBlock == NULL) { cout << "Nothing to restore." << endl; return; }
    *tamperedBlock = backupBlock;
    tamperedBlock = NULL;
    cout << "Original block restored." << endl;
}

// Extra features

void avalancheDemo() {
    string first = readLine("First text: ");
    string second = readLine("Second text (change one character): ");
    cout << "SwapHash 1: " << swapHash(first) << endl;
    cout << "SwapHash 2: " << swapHash(second) << endl;
}

void displayStatistics() {
    int mined = chain.length - 1;
    int confirmed = 0;
    Block* current = chain.genesis;
    while (current != NULL) {
        if (current->count > 0) confirmed = confirmed + current->count - 1;  // skip coinbase
        current = current->next;
    }
    cout << "--- NUSTSwap Statistics ---" << endl;
    cout << "Blocks mined: " << mined << endl;
    cout << "Confirmed transactions: " << confirmed << " | Pending: " << pool.count << endl;
    if (timedBlocks > 0)
        cout << "Average mining time (this session): " << totalMiningTime / timedBlocks << " ms" << endl;
    cout << "Total hash attempts: " << totalAttempts << endl;
    if (walletCount > 0) {
        int best = 0;
        for (int i = 1; i < walletCount; i++) {
            if (wallets[i].balance > wallets[best].balance) best = i;
        }
        cout << "Richest wallet: " << wallets[best].name
            << " (" << wallets[best].balance << ")" << endl;
    }
    cout << "Total fees collected: " << totalFees << endl;
    cout << "Resources: " << resourceCount << " | Items listed: " << itemCount << endl;
    cout << "Rejected: " << rejectedCount << endl;
    for (int i = 0; i < rejectedCount; i++) cout << "  - " << rejectedList[i] << endl;
}

// Frees every block created with 'new'
void freeBlockchain() {
    Block* current = chain.genesis;
    while (current != NULL) {
        Block* nextBlock = current->next;
        delete current;
        current = nextBlock;
    }
    chain.genesis = NULL;
    chain.latest = NULL;
    chain.length = 0;
}

// Save and load (one "name=value" per line)

void writeTransaction(ofstream& out, Transaction t) {
    out << "id=" << t.id << "\nsender=" << t.sender << "\nreceiver=" << t.receiver
        << "\namount=" << t.amount << "\nfee=" << t.fee << "\ntime=" << t.timestamp
        << "\nchecksum=" << t.checksum << "\nstatus=" << t.status
        << "\nnote=" << t.note << "\nitem=" << t.itemIndex << "\n";
}

void saveData() {
    if (tamperedBlock != NULL) { cout << "Restore the tampered block first." << endl; return; }
    ofstream out(SAVE_FILE.c_str());
    if (!out) { cout << "Could not open the file." << endl; return; }

    out << "wallets=" << walletCount << "\n";
    for (int i = 0; i < walletCount; i++) {
        Wallet w = wallets[i];
        out << "name=" << w.name << "\naddress=" << w.address
            << "\nbalance=" << w.balance << "\npoints=" << w.points << "\n";
    }
    out << "resources=" << resourceCount << "\n";
    for (int i = 0; i < resourceCount; i++) {
        out << "title=" << resources[i].title << "\ntype=" << resources[i].type
            << "\nby=" << resources[i].owner << "\n";
    }
    out << "items=" << itemCount << "\n";
    for (int i = 0; i < itemCount; i++) {
        out << "itemname=" << items[i].name << "\nowner=" << items[i].owner
            << "\nprice=" << items[i].price << "\nstate=" << items[i].status << "\n";
    }
    out << "nextid=" << nextId << "\nattempts=" << totalAttempts
        << "\nfees=" << totalFees << "\n";
    out << "pool=" << pool.count << "\n";
    for (int i = 0; i < pool.count; i++) writeTransaction(out, pool.list[i]);
    out << "blocks=" << chain.length << "\n";
    for (Block* b = chain.genesis; b != NULL; b = b->next) {
        out << "index=" << b->index << "\ntimestamp=" << b->timestamp
            << "\nprevious=" << b->previousHash << "\nmerkle=" << b->merkleRoot
            << "\nhash=" << b->hash << "\nnonce=" << b->nonce
            << "\ndifficulty=" << b->difficulty << "\ndata=" << b->data
            << "\ncount=" << b->count << "\n";
        for (int i = 0; i < b->count; i++) writeTransaction(out, b->transactions[i]);
    }
    out.close();
    if (out) cout << "Saved to " << SAVE_FILE << endl;
    else cout << "Saving failed." << endl;
}

bool loadOk;      // becomes false at the first damaged line
int lineNumber;

// Reads one line that must start with "key="
string readText(ifstream& in, string key) {
    string line;
    if (!loadOk) return "";
    lineNumber++;
    if (!getline(in, line)) { loadOk = false; return ""; }
    if (line.length() > 0 && line[line.length() - 1] == '\r') line.erase(line.length() - 1);
    if (line.find(key + "=") != 0) { loadOk = false; return ""; }
    return line.substr(key.length() + 1);
}

// Reads a number and checks that it is inside the allowed range
long long readValue(ifstream& in, string key, long long low, long long high) {
    string s = readText(in, key);
    if (!loadOk) return low;
    int start = (s.length() > 0 && s[0] == '-') ? 1 : 0;
    if ((int)s.length() == start || s.length() > 15) { loadOk = false; return low; }
    long long value = 0;
    for (int i = start; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') { loadOk = false; return low; }
        value = value * 10 + (s[i] - '0');
    }
    if (start == 1) value = -value;
    if (value < low || value > high) { loadOk = false; return low; }
    return value;
}

Transaction readTransaction(ifstream& in) {
    Transaction t;
    t.id = readValue(in, "id", 0, 100000);
    t.sender = readText(in, "sender");
    t.receiver = readText(in, "receiver");
    t.amount = readValue(in, "amount", -1000000, 1000000);
    t.fee = readValue(in, "fee", -1000000, 1000000);
    t.timestamp = readValue(in, "time", 0, 999999999999LL);
    t.checksum = readValue(in, "checksum", 0, 4294967295LL);
    t.status = readText(in, "status");
    t.note = readText(in, "note");
    t.itemIndex = readValue(in, "item", -1, MAX_ITEMS - 1);
    return t;
}

void loadData() {
    ifstream in(SAVE_FILE.c_str());
    if (!in) { cout << "No saved file found." << endl; return; }

    freeBlockchain();           // no memory leak: delete the old chain first
    tamperedBlock = NULL;
    loadOk = true;
    lineNumber = 0;

    walletCount = readValue(in, "wallets", 0, MAX_WALLETS);
    for (int i = 0; i < walletCount; i++) {
        Wallet w;
        w.name = readText(in, "name");
        w.address = readText(in, "address");
        w.balance = readValue(in, "balance", -1000000, 1000000);
        w.points = readValue(in, "points", 0, 1000000);
        // Recreate the expected address and check that the saved address matches.
        Wallet real = makeWallet(i, w.name);
        if (w.address != real.address) loadOk = false;
        wallets[i] = w;
    }
    resourceCount = readValue(in, "resources", 0, MAX_RESOURCES);
    for (int i = 0; i < resourceCount; i++) {
        resources[i].title = readText(in, "title");
        resources[i].type = readText(in, "type");
        resources[i].owner = readText(in, "by");
    }
    itemCount = readValue(in, "items", 0, MAX_ITEMS);
    for (int i = 0; i < itemCount; i++) {
        items[i].name = readText(in, "itemname");
        items[i].owner = readValue(in, "owner", 0, walletCount - 1);
        items[i].price = readValue(in, "price", 1, 999999);
        items[i].status = readText(in, "state");
    }
    nextId = readValue(in, "nextid", 1, 100000);
    totalAttempts = readValue(in, "attempts", 0, 2000000000);
    totalFees = readValue(in, "fees", 0, 2000000000);
    pool.count = readValue(in, "pool", 0, MAX_POOL);
    for (int i = 0; i < pool.count; i++) pool.list[i] = readTransaction(in);

    int blocks = readValue(in, "blocks", 1, 1000);
    for (int i = 0; i < blocks && loadOk; i++) {
        Block* b = new Block;
        b->index = readValue(in, "index", 0, 100000);
        b->timestamp = readValue(in, "timestamp", 0, 999999999999LL);
        b->previousHash = readText(in, "previous");
        b->merkleRoot = readText(in, "merkle");
        b->hash = readText(in, "hash");
        b->nonce = readValue(in, "nonce", 0, 2000000000);
        b->difficulty = readValue(in, "difficulty", 0, 8);
        b->data = readText(in, "data");
        b->count = readValue(in, "count", 0, MAX_BLOCK_TX);
        for (int j = 0; j < b->count; j++) b->transactions[j] = readTransaction(in);
        b->next = NULL;
        if (chain.genesis == NULL) chain.genesis = b;
        else chain.latest->next = b;
        chain.latest = b;
        chain.length++;
    }
    string extra;
    if (loadOk && getline(in, extra)) { loadOk = false; lineNumber++; }

    totalMiningTime = 0;
    timedBlocks = 0;

    if (!loadOk) {
        cout << "LOAD FAILED: file is damaged or edited at line " << lineNumber << endl;
        freeBlockchain();
        walletCount = resourceCount = itemCount = pool.count = 0;
        nextId = 1;
        totalAttempts = totalFees = 0;
        createGenesisBlock();      // start again with a clean chain
        dataInvalid = false;
        return;
    }
    cout << "File loaded. Running verification..." << endl;
    dataInvalid = !verifyBlockchain();
    if (dataInvalid) cout << "Changes are locked. You can still view blocks or load again." << endl;
}

void displayMenu() {
    cout << "\n========== NUSTSwap ==========\n"
        << " 1. Create wallet         11. Mine block\n"
        << " 2. Add sample students   12. Show blockchain\n"
        << " 3. Wallets and balances  13. Block details\n"
        << " 4. Share resource        14. Transaction history\n"
        << " 5. Browse resources      15. Verify blockchain\n"
        << " 6. List reusable item    16. Tamper demo\n"
        << " 7. Browse items          17. Restore tampered block\n"
        << " 8. Send CampusCoins      18. SwapHash avalanche demo\n"
        << " 9. Exchange for item     19. Statistics\n"
        << "10. Show mempool          20. Save to file\n"
        << " 0. Exit                  21. Load from file\n";
}

int main() {
    pool.count = 0;
    chain.difficulty = DIFFICULTY;
    chain.reward = REWARD;
    createGenesisBlock();
    cout << "Welcome to NUSTSwap! CampusCoins are fictional demo units." << endl;

    int choice = -1;
    while (choice != 0) {
        displayMenu();
        choice = readNumber("Enter choice: ");

        // options that change data are blocked after a bad file is loaded
        bool changes = choice == 1 || choice == 2 || choice == 4 || choice == 6 ||
            choice == 8 || choice == 9 || choice == 11 || choice == 16 ||
            choice == 20;
        if (dataInvalid && changes) {
            cout << "Loaded data is invalid. Fix the file and load it again." << endl;
        }
        else if (choice == 1) createWallet();
        else if (choice == 2) addSampleStudents();
        else if (choice == 3) displayWallets();
        else if (choice == 4) addResource();
        else if (choice == 5) displayResources();
        else if (choice == 6) listItem();
        else if (choice == 7) displayItems();
        else if (choice == 8) createTransaction();
        else if (choice == 9) exchangeItem();
        else if (choice == 10) displayMempool();
        else if (choice == 11) mineBlock();
        else if (choice == 12) displayBlockchain();
        else if (choice == 13) displayBlockDetails();
        else if (choice == 14) displayHistory();
        else if (choice == 15) verifyBlockchain();
        else if (choice == 16) tamperDemo();
        else if (choice == 17) restoreBlock();
        else if (choice == 18) avalancheDemo();
        else if (choice == 19) displayStatistics();
        else if (choice == 20) saveData();
        else if (choice == 21) loadData();
        else if (choice != 0) cout << "Invalid choice. Try again." << endl;
    }

    displayStatistics();    // end of session report
    freeBlockchain();
    cout << "Goodbye!" << endl;
    return 0;
}