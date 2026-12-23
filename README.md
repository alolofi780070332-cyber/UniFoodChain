# UniFoodChain – Blockchain Simulator

## Project Description
UniFoodChain is a C++ blockchain simulator for a campus food-token economy.

It allows students and the university cafeteria to transfer food tokens securely.

## Main Features
- Create Wallets
- Create Transactions
- Digital Signatures
- Mining Blocks
- Blockchain Verification
- Tamper Demonstration
- Avalanche Effect Demo
- Time-Locked Transactions

## Technologies
- C++
- Structures
- Arrays
- Pointers
- Linked Lists
- Custom Hash Function

## Mining Reward
25 Tokens

## How to Compile and Run

```
g++ -std=c++11 UniFoodChain.cpp -o UniFoodChain
./UniFoodChain
```

On Windows, run `UniFoodChain.exe`. In Dev-C++, add `-std=c++11` in Tools > Compiler Options first.

## User Manual

When the program starts, it creates the Genesis Block and two wallets:
Abdul Qawi (100 tokens) and NUST Cafeteria (50 tokens).
Type the number of an option and press Enter.

1. **Create Wallet:** enter the owner name and the first balance. The program shows the new wallet address (it starts with `UF_`).
2. **Create Transaction:** enter the sender address, receiver address, amount, fee and unlock block. Use `0` for an immediate transaction. Use a block number (for example `3`) to lock it until that block. The program checks the balance, signs the transaction and puts it in the mempool.
3. **Mine Block:** enter the miner wallet address. The program takes the ready transactions (highest fee first), finds a hash that starts with `00`, and adds the block. The miner gets 25 tokens plus the fees.
4. **Verify Blockchain:** checks the hashes, links, Proof-of-Work, Merkle roots, unlock blocks and signatures. It shows `[VALID]` or `[INVALID]`.
5. **Chain Explorer:** shows all blocks, their transactions, and all wallets with their balances.
6. **Tamper Demonstration:** changes a block link for a moment to show that verification finds the change. Mine at least one block first.
7. **Avalanche Effect Demo:** enter two similar texts and compare their hashes.
8. **Exit:** closes the program. The chain is kept in memory only, so it is not saved.

Tip: copy wallet addresses exactly as shown in the wallet list.



## GitHub Repository

[UniFoodChain - GitHub Repository](https://github.com/alolofi780070332-cyber/UniFoodChain)
