# NUSTSwap
A C++ blockchain-based campus exchange system featuring student wallets, CampusCoins, resource sharing, item exchanges, transaction validation, Proof-of-Work mining, blockchain verification, tamper detection.
# NUSTSwap – Campus Blockchain Exchange System

# Connecting Students Through Trust and Knowledge.

NUSTSwap is a C++ console-based blockchain simulation developed as a CS110 Semester Project. It provides a campus-based platform where students can exchange reusable items, share academic resources, and transfer fictional digital currency called CampusCoins.

The system demonstrates fundamental blockchain concepts through student wallets, transaction processing, block mining, hash generation, blockchain verification, and file handling.

# Features

1. Student Wallet Management

- Create individual student wallets.

- Generate unique wallet addresses.

- Assign an initial balance of 100 CampusCoins.

- View wallet balances and contribution points.

- Prevent duplicate wallet creation.

2. CampusCoin Transactions

- Transfer CampusCoins between students.

- Choose between low and high transaction fees.

- Validate sender, receiver, and available balance.

- Prevent self-transfers and insufficient-balance transactions.

3. Academic Resource Sharing

- Share academic resources such as:

- Notes

- Past Papers

- Quizzes

- Study Guides

- Include a moderator approval system.

- Award 10 contribution points for each approved resource.

4. Reusable Item Exchange

- List reusable items with their prices in CampusCoins.

- Browse available items.

- Purchase items using CampusCoins.

- Track item statuses: Available, Pending, and Exchanged.

- Update item ownership after confirmed transactions.

5. Blockchain Implementation

- Create a Genesis Block.

- Maintain blocks using a linked list.

- Generate custom SwapHash values.

- Calculate Merkle Roots for block transactions.

- Link blocks using previous hashes.

- Implement Proof-of-Work mining using nonce values.

- Reward miners with 10 CampusCoins plus collected transaction fees.

6. Mempool and Transaction Management

- Store pending transactions in a mempool.

- Validate transactions using checksums.

- Prioritize transactions with higher fees.

- Process up to three normal transactions per block.

- Maintain pending, confirmed, and rejected transaction records.

7. Blockchain Verification and Tamper Detection

- Verify block hashes and previous-hash links.

- Validate Merkle Roots and Proof-of-Work.

- Detect modified transaction data.

- Check for repeated transaction IDs and double-spending.

- Verify wallet balances and item ownership.

- Demonstrate different blockchain tampering scenarios.

- Restore the original block after tampering demonstrations.

8. File Handling

- Save blockchain data and application records to a text file.

- Load previously saved data.

- Validate file structure and stored values.

- Detect damaged or modified save files.

- Verify the blockchain after loading saved data.

9. Additional Features

- SwapHash avalanche effect demonstration.

- Blockchain explorer and individual block details.

- Confirmed, pending, and rejected transaction history.

- Mining statistics and performance tracking.

- Session summary.

# Technologies and Concepts Used

- Language: C++

- Libraries: iostream, fstream, string, ctime

# Programming Concepts:

- Structures

- Arrays

- Functions

- Pointers

- Linked Lists

- Loops and Conditional Statements

- String Manipulation

- File Handling

- Dynamic Memory Allocation

- Searching and Sorting

- Input Validation

- Hashing and Blockchain Fundamentals
