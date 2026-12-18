#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
#include <ctime>
#include <cstdlib>
using namespace std;
// ---------- Constants ----------
const int MAX_WALLETS = 50;
const int MAX_POOL = 50;
const int MAX_TX = 10;
const int DIFFICULTY = 2;
const double MINING_REWARD = 25.0;

struct Wallet {
    string name, address;
    int publicKey, privateKey;
    double initialBalance, balance;
};

struct Transaction {
    int id;
    string sender, receiver;
    double amount, fee;
    long timestamp;
    int unlockBlock, signature;
};

struct Block {
    int index, nonce, difficulty, txCount;
    long timestamp;
    string previousHash, merkleRoot, hash;
    Transaction transactions[MAX_TX];
    Block* next;
};

struct Blockchain {
    Block* first;
    Block* last;
    int length;
};

struct Mempool {
    Transaction items[MAX_POOL];
    int count;
};

// ---------- Custom Hash ----------
string hex8(unsigned int value) {
    const char digits[] = "0123456789abcdef";
    string result = "00000000";
    for (int i = 7; i >= 0; --i) {
        result[i] = digits[value % 16];
        value /= 16;
    }
    return result;
}

string customHash(const string& text) {
    // Constants derived from registration number 0000010185826
    unsigned int h1 = 10185826u, h2 = 1018u, h3 = 5826u;
    for (size_t i = 0; i < text.size(); ++i) {
        unsigned int ch = (unsigned char)text[i];
        h1 = (h1 * 31u + ch + (unsigned int)i) ^ (h2 << 3);
        h2 = (h2 * 37u + ch * 7u) ^ (h1 >> 2);
        h3 = h3 * 41u + h1 + h2;
    }
    h1 ^= h3 >> 4;
    h2 ^= h1 << 5;
    return hex8(h1) + hex8(h2);
}

// ---------- Wallets and Digital Signatures ----------
void createKeys(const string& name, int number, Wallet& w) {
    int seed = 10185826 + (number + 1) * 97;
    string hashedName = customHash(name + to_string(number));
    int total = 0;
    for (size_t i = 0; i < hashedName.size(); ++i) total += (unsigned char)hashedName[i];
    w.privateKey = (seed * 13 + total) % 90000 + 10000;
    w.publicKey = (w.privateKey * 3 + 17) % 90000 + 10000;
    w.address = "UF_" + customHash(to_string(w.publicKey) + name).substr(0, 8);
}

bool createWallet(Wallet wallets[], int& count, const string& name, double balance) {
    if (count >= MAX_WALLETS || name.empty() || balance < 0) return false;
    Wallet w;
    w.name = name;
    createKeys(name, count, w);
    w.initialBalance = w.balance = balance;
    wallets[count++] = w;
    return true;
}

int findWallet(const Wallet wallets[], int count, const string& address) {
    for (int i = 0; i < count; ++i)
        if (wallets[i].address == address) return i;
    return -1;
}

string txData(const Transaction& tx) {
    ostringstream out;
    out << tx.id << '|' << tx.sender << '|' << tx.receiver << '|'
        << fixed << setprecision(4) << tx.amount << '|' << tx.fee << '|'
        << tx.timestamp << '|' << tx.unlockBlock;
    return out.str();
}

int makeSignature(const Transaction& tx, int privateKey) {
    int publicKey = (privateKey * 3 + 17) % 90000 + 10000;
    string h = customHash(txData(tx) + "#" + to_string(publicKey));
    long long value = 7;
    for (size_t i = 0; i < h.size(); ++i)
        value = (value * 33 + (unsigned char)h[i] + publicKey % 101) % 1000000007LL;
    return (int)value;
}

bool validSignature(const Transaction& tx, int publicKey) {
    string h = customHash(txData(tx) + "#" + to_string(publicKey));
    long long value = 7;
    for (size_t i = 0; i < h.size(); ++i)
        value = (value * 33 + (unsigned char)h[i] + publicKey % 101) % 1000000007LL;
    return tx.signature == (int)value;
}

// ---------- Blocks and Blockchain ----------
string merkleRoot(const Transaction tx[], int count) {
    if (count == 0) return customHash("EMPTY_BLOCK");
    string level[MAX_TX];
    for (int i = 0; i < count; ++i)
        level[i] = customHash(txData(tx[i]) + "|" + to_string(tx[i].signature));
    while (count > 1) {
        int next = 0;
        for (int i = 0; i < count; i += 2) {
            string right = (i + 1 < count) ? level[i + 1] : level[i];
            level[next++] = customHash(level[i] + right);
        }
        count = next;
    }
    return level[0];
}

string blockHash(const Block* b) {
    ostringstream out;
    out << b->index << '|' << b->timestamp << '|' << b->previousHash << '|'
        << b->merkleRoot << '|' << b->nonce << '|' << b->difficulty << '|'
        << b->txCount;
    for (int i = 0; i < b->txCount; ++i)
        out << '|' << txData(b->transactions[i]) << ':' << b->transactions[i].signature;
    return customHash(out.str());
}

bool hasProof(const string& hash, int difficulty) {
    for (int i = 0; i < difficulty; ++i)
        if (hash[i] != '0') return false;
    return true;
}

void mineProof(Block* b) {
    b->nonce = 0;
    do {
        b->hash = blockHash(b);
        if (hasProof(b->hash, b->difficulty)) break;
        ++b->nonce;
    } while (true);
}

void initializeChain(Blockchain& chain) {
    chain.first = chain.last = new Block;
    chain.length = 1;
    Block* g = chain.first;
    g->index = 0;
    g->timestamp = (long)time(0);
    g->previousHash = "0000000000000000";
    g->difficulty = DIFFICULTY;
    g->txCount = 1;
    g->next = 0;

    Transaction identity;
    identity.id = 0;
    identity.sender = "GENESIS";
    identity.receiver = "Abdul Qawi Nafaa Abdul Qawi (0000010185826)";
    identity.amount = identity.fee = 0;
    identity.timestamp = g->timestamp;
    identity.unlockBlock = 0;
    identity.signature = 10185826;
    g->transactions[0] = identity;
    g->merkleRoot = customHash("UniFoodChain Genesis | Abdul Qawi Nafaa Abdul Qawi | Regn: 0000010185826 | Fair Campus Food Tokens");
    mineProof(g);
}

void showWallets(const Wallet wallets[], int count) {
    cout << "\n--- Wallets ---\n";
    for (int i = 0; i < count; ++i)
        cout << i + 1 << ". " << wallets[i].name << " | Address: " << wallets[i].address
        << " | Balance: " << wallets[i].balance << " | Public Key: " << wallets[i].publicKey
        << " | Private Key: " << wallets[i].privateKey << '\n';
}

// ---------- Transactions and Mempool ----------
bool addTransaction(Mempool& pool, Wallet wallets[], int walletCount, int id,
    const string& from, const string& to, double amount,
    double fee, int unlockHeight, string& message) {
    int s = findWallet(wallets, walletCount, from);
    int r = findWallet(wallets, walletCount, to);
    if (pool.count == MAX_POOL) message = "Mempool is full.";
    else if (s < 0 || r < 0) message = "Wallet address not found.";
    else if (s == r) message = "Self-transfer is not allowed.";
    else if (amount <= 0 || fee < 0 || unlockHeight < 0) message = "Invalid amount, fee or unlock height.";
    else {
        double reserved = 0;
        for (int i = 0; i < pool.count; ++i)
            if (pool.items[i].sender == from) reserved += pool.items[i].amount + pool.items[i].fee;
        if (wallets[s].balance - reserved < amount + fee) message = "Insufficient balance.";
        else {
            Transaction tx;
            tx.id = id; tx.sender = from; tx.receiver = to;
            tx.amount = amount; tx.fee = fee; tx.timestamp = (long)time(0);
            tx.unlockBlock = unlockHeight;
            tx.signature = makeSignature(tx, wallets[s].privateKey);
            if (!validSignature(tx, wallets[s].publicKey)) message = "Signature check failed.";
            else {
                pool.items[pool.count++] = tx;
                message = "Transaction signed and added to Mempool. ID: " + to_string(id);
                return true;
            }
        }
    }
    return false;
}

bool mineBlock(Blockchain& chain, Mempool& pool, Wallet wallets[], int walletCount,
    const string& minerAddress, int& nextId) {
    int miner = findWallet(wallets, walletCount, minerAddress);
    if (miner < 0) { cout << "Miner wallet not found.\n"; return false; }

    // Highest-fee transactions are considered first.
    for (int i = 0; i < pool.count - 1; ++i)
        for (int j = 0; j < pool.count - i - 1; ++j)
            if (pool.items[j].fee < pool.items[j + 1].fee) {
                Transaction temp = pool.items[j];
                pool.items[j] = pool.items[j + 1];
                pool.items[j + 1] = temp;
            }

    Block* b = new Block;
    b->index = chain.last->index + 1;
    b->timestamp = (long)time(0);
    b->previousHash = chain.last->hash;
    b->difficulty = DIFFICULTY;
    b->txCount = 1;
    b->next = 0;

    Transaction reward;
    reward.id = nextId++;
    reward.sender = "COINBASE"; reward.receiver = minerAddress;
    reward.amount = MINING_REWARD; reward.fee = 0;
    reward.timestamp = b->timestamp; reward.unlockBlock = b->index;
    reward.signature = 10185826;
    b->transactions[0] = reward;

    bool selected[MAX_POOL] = { false };
    double fees = 0;
    for (int i = 0; i < pool.count && b->txCount < MAX_TX; ++i) {
        if (pool.items[i].unlockBlock <= b->index) {
            b->transactions[b->txCount++] = pool.items[i];
            fees += pool.items[i].fee;
            selected[i] = true;
        }
    }
    b->transactions[0].amount += fees;
    b->merkleRoot = merkleRoot(b->transactions, b->txCount);
    mineProof(b);

    // Apply confirmed transfers only after successful mining.
    for (int i = 0; i < b->txCount; ++i) {
        Transaction& tx = b->transactions[i];
        if (tx.sender == "COINBASE") wallets[miner].balance += tx.amount;
        else {
            int s = findWallet(wallets, walletCount, tx.sender);
            int r = findWallet(wallets, walletCount, tx.receiver);
            if (s >= 0) wallets[s].balance -= tx.amount + tx.fee;
            if (r >= 0) wallets[r].balance += tx.amount;
        }
    }

    int remaining = 0;
    for (int i = 0; i < pool.count; ++i)
        if (!selected[i]) pool.items[remaining++] = pool.items[i];
    pool.count = remaining;

    chain.last->next = b;
    chain.last = b;
    ++chain.length;
    cout << "Block #" << b->index << " mined. Hash: " << b->hash
        << " | Nonce: " << b->nonce << " | Transactions: " << b->txCount << '\n';
    return true;
}

// ---------- Verification and Display ----------
bool verifyChain(const Blockchain& chain, const Wallet wallets[], int walletCount) {
    const Block* current = chain.first;
    const Block* previous = 0;
    while (current) {
        if (blockHash(current) != current->hash) return false;
        if (current->index == 0) {
            if (current->previousHash != "0000000000000000") return false;
        }
        else if (!previous || current->previousHash != previous->hash) return false;
        if (!hasProof(current->hash, current->difficulty)) return false;
        if (current->index > 0 && merkleRoot(current->transactions, current->txCount) != current->merkleRoot) return false;
        for (int i = 0; i < current->txCount; ++i) {
            const Transaction& tx = current->transactions[i];
            if (tx.unlockBlock > current->index) return false;
            if (tx.sender != "GENESIS" && tx.sender != "COINBASE") {
                int sender = findWallet(wallets, walletCount, tx.sender);
                if (sender < 0 || !validSignature(tx, wallets[sender].publicKey)) return false;
            }
        }
        previous = current;
        current = current->next;
    }
    return true;
}

void exploreChain(const Blockchain& chain) {
    cout << "\nChain length: " << chain.length << '\n';
    const Block* b = chain.first;
    while (b) {
        cout << "Block #" << b->index << " | Hash: " << b->hash
            << " | Previous: " << b->previousHash << " | Nonce: " << b->nonce
            << " | Transactions: " << b->txCount << '\n';
        for (int i = 0; i < b->txCount; ++i) {
            const Transaction& tx = b->transactions[i];
            cout << "  TX " << tx.id << ": " << tx.sender << " -> " << tx.receiver
                << " | Amount: " << tx.amount << " | Fee: " << tx.fee
                << " | Unlock: " << tx.unlockBlock << '\n';
        }
        b = b->next;
    }
}

void freeChain(Blockchain& chain) {
    Block* b = chain.first;
    while (b) { Block* next = b->next; delete b; b = next; }
    chain.first = chain.last = 0;
    chain.length = 0;
}

int main() {
    Blockchain chain;
    Mempool pool;
    pool.count = 0;
    Wallet wallets[MAX_WALLETS];
    int walletCount = 0, nextTxId = 1;

    initializeChain(chain);
    createWallet(wallets, walletCount, "Abdul Qawi", 100.0);
    createWallet(wallets, walletCount, "NUST Cafeteria", 50.0);

    cout << "=== UniFoodChain: Campus Food-Token Economy ===\n";
    cout << "Genesis Block created | Difficulty: 2 | Mining reward: 25 tokens\n";

    bool running = true;
    while (running) {
        cout << "\n--- Main Menu ---\n"
            << "1. Create Wallet\n2. Create Transaction\n3. Mine Block\n"
            << "4. Verify Blockchain\n5. Chain Explorer\n6. Tamper Demonstration\n"
            << "7. Avalanche Effect Demo\n8. Exit\nSelect option: ";
        int choice;
        if (!(cin >> choice)) { cin.clear(); cin.ignore(10000, '\n'); cout << "Enter a number.\n"; continue; }

        if (choice == 1) {
            string name; double balance;
            cout << "Owner name: "; cin.ignore(10000, '\n'); getline(cin, name);
            cout << "Initial balance: "; cin >> balance;
            if (createWallet(wallets, walletCount, name, balance))
                cout << "Wallet created: " << wallets[walletCount - 1].address << '\n';
            else cout << "Could not create wallet.\n";
        }
        else if (choice == 2) {
            showWallets(wallets, walletCount);
            string from, to; double amount, fee; int unlock;
            cout << "Sender address: "; cin >> from;
            cout << "Receiver address: "; cin >> to;
            cout << "Amount: "; cin >> amount;
            cout << "Fee: "; cin >> fee;
            cout << "Unlock block (0 = immediate): "; cin >> unlock;
            string message;
            addTransaction(pool, wallets, walletCount, nextTxId++, from, to,
                amount, fee, unlock, message);
            cout << message << '\n';
        }
        else if (choice == 3) {
            showWallets(wallets, walletCount);
            string miner; cout << "Miner wallet address: "; cin >> miner;
            mineBlock(chain, pool, wallets, walletCount, miner, nextTxId);
        }
        else if (choice == 4) {
            cout << (verifyChain(chain, wallets, walletCount) ? "[VALID] Blockchain is correct.\n" : "[INVALID] Blockchain problem detected.\n");
        }
        else if (choice == 5) {
            exploreChain(chain);
            showWallets(wallets, walletCount);
        }
        else if (choice == 6) {
            if (chain.length < 2) cout << "Mine a block first to demonstrate tampering.\n";
            else {
                string saved = chain.last->previousHash;
                chain.last->previousHash = "fake_previous_hash";
                cout << (verifyChain(chain, wallets, walletCount) ? "No tampering detected.\n" : "Tampering detected!\n");
                chain.last->previousHash = saved;
            }
        }
        else if (choice == 7) {
            string a, b;
            cout << "Original text: "; cin >> a;
            cout << "Changed text: "; cin >> b;
            cout << "Hash 1: " << customHash(a) << "\nHash 2: " << customHash(b) << '\n';
        }
        else if (choice == 8) running = false;
        else cout << "Invalid option.\n";
    }

    freeChain(chain);
    cout << "Goodbye!\n";
    return 0;
}
