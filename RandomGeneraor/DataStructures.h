#pragma once

#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <random>
#include <algorithm>
#include <sstream>

// Random number generator: "Coin toss, Method 2" (18 bits per number)
class CoinBitGenerator {
private:
    static constexpr int BitsCount = 18;
    static constexpr int MaxValue = 1 << BitsCount; // 2^18 = 262144

    std::mt19937 rng;
    std::uniform_int_distribution<int> coinDist{ 0, 1 };

    // Single coin toss: returns 0 or 1
    int flipCoin() {
        return coinDist(rng);
    }

public:
    CoinBitGenerator() : rng(std::random_device{}()) {}

    // Generates an 18-bit integer in [0 .. 2^18 - 1]
    int next18BitInt() {
        int number = 0;
        for (int i = 0; i < BitsCount; ++i) {
            int bit = flipCoin();
            number = (number << 1) | bit;
        }
        return number;
    }

    // Generates a floating-point number in [0, 1)
    double nextDouble() {
        return static_cast<double>(next18BitInt()) / MaxValue;
    }

    // Generates an integer in [minVal, maxInclusive]
    int nextRange(int minVal, int maxInclusive) {
        int span = maxInclusive - minVal + 1;
        return minVal + static_cast<int>(nextDouble() * span);
    }
};

// Record model
struct Record {
    int id = 0;
    std::string key;
    std::vector<std::string> words;

    std::string toString() const {
        std::ostringstream oss;
        oss << "Record #" << std::setw(2) << std::setfill('0') << id
            << " | Key: " << std::left << std::setw(8) << std::setfill(' ') << key
            << " | Text: ";
        for (size_t i = 0; i < words.size(); ++i) {
            oss << words[i] << (i + 1 < words.size() ? " " : "");
        }
        return oss.str();
    }
};

// Linked list node for the hash table
struct HashNode {
    std::string key;
    Record value;
    HashNode* next;

    HashNode(const std::string& k, const Record& v)
        : key(k), value(v), next(nullptr) {
    }
};

// Hash table: sum of character codes, separate chaining, m = 32
class ChainedHashTable {
private:
    int m;
    std::vector<HashNode*> buckets;

public:
    explicit ChainedHashTable(int size = 32) : m(size), buckets(size, nullptr) {}

    ~ChainedHashTable() {
        for (HashNode* head : buckets) {
            while (head != nullptr) {
                HashNode* temp = head;
                head = head->next;
                delete temp;
            }
        }
    }

    // Disable copying to prevent double-free of linked list nodes
    ChainedHashTable(const ChainedHashTable&) = delete;
    ChainedHashTable& operator=(const ChainedHashTable&) = delete;

    // Hash function: sum of ASCII character codes mod m
    int hash(const std::string& key) const {
        int sum = 0;
        for (unsigned char c : key) {
            sum += c;
        }
        return sum % m;
    }

    void insert(const Record& record) {
        int index = hash(record.key);
        HashNode* newNode = new HashNode(record.key, record);

        if (buckets[index] == nullptr) {
            buckets[index] = newNode;
        }
        else {
            HashNode* current = buckets[index];
            while (current->next != nullptr) {
                current = current->next;
            }
            current->next = newNode;
        }
    }

    // Searches for a record by key K and returns the pointer and bucket index
    std::pair<Record*, int> search(const std::string& key) const {
        int index = hash(key);
        HashNode* current = buckets[index];

        while (current != nullptr) {
            if (current->key == key) {
                return { &current->value, index };
            }
            current = current->next;
        }
        return { nullptr, index };
    }

    void print() const {
        std::cout << "=== HASH TABLE (m = " << m << ", sum of char codes, separate chaining) ===\n";
        for (int i = 0; i < m; ++i) {
            std::cout << "Bucket [" << std::setw(2) << std::setfill('0') << i << std::setfill(' ') << "]: ";
            HashNode* current = buckets[i];
            if (current == nullptr) {
                std::cout << "empty\n";
            }
            else {
                while (current != nullptr) {
                    std::cout << current->key << " (#" << current->value.id << ")";
                    if (current->next != nullptr) {
                        std::cout << " -> ";
                    }
                    current = current->next;
                }
                std::cout << "\n";
            }
        }
    }
};

// Inverted index
class InvertedIndex {
private:
    std::map<std::string, std::vector<int>> index;

public:
    explicit InvertedIndex(const std::vector<std::string>& vocabulary) {
        for (const auto& word : vocabulary) {
            index[word] = {};
        }
    }

    void addRecord(const Record& record) {
        // Deduplicate words within a single record so posting lists contain unique IDs
        std::set<std::string> uniqueWords(record.words.begin(), record.words.end());
        for (const auto& word : uniqueWords) {
            index[word].push_back(record.id);
        }
    }

    std::vector<int> getPostingList(const std::string& word) const {
        auto it = index.find(word);
        if (it != index.end()) {
            return it->second;
        }
        return {};
    }

    void print() const {
        std::cout << "\n=== INVERTED INDEX (word -> posting list) ===\n";
        for (const auto& [word, postings] : index) {
            std::cout << std::left << std::setw(10) << word << " -> [";
            if (postings.empty()) {
                std::cout << "no occurrences";
            }
            else {
                for (size_t i = 0; i < postings.size(); ++i) {
                    std::cout << postings[i] << (i + 1 < postings.size() ? ", " : "");
                }
            }
            std::cout << "]\n";
        }
    }
};
