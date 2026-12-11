#include "DataStructures.h"
#include <cctype>
#include <iterator>

std::string toLowerTrimmed(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    std::string trimmed = str.substr(first, last - first + 1);

    std::transform(trimmed.begin(), trimmed.end(), trimmed.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return trimmed;
}

std::vector<Record> generateRecords(CoinBitGenerator& rng, const std::vector<std::string>& vocabulary, int count) {
    std::vector<Record> records;
    records.reserve(count);
    std::set<std::string> usedKeys;

    for (int id = 1; id <= count; ++id) {
        // Generate a unique key of 3-8 lowercase Latin letters
        std::string key;
        do {
            int keyLen = rng.nextRange(3, 8);
            key.clear();
            key.reserve(keyLen);
            for (int j = 0; j < keyLen; ++j) {
                char c = static_cast<char>(rng.nextRange('a', 'z'));
                key.push_back(c);
            }
        } while (!usedKeys.insert(key).second);

        // Generate text of 3-6 words sampled from the 15-word vocabulary
        int wordsCount = rng.nextRange(3, 6);
        std::vector<std::string> words;
        words.reserve(wordsCount);
        for (int j = 0; j < wordsCount; ++j) {
            int wordIdx = rng.nextRange(0, static_cast<int>(vocabulary.size()) - 1);
            words.push_back(vocabulary[wordIdx]);
        }

        records.push_back(Record{ id, key, words });
    }

    return records;
}

void printMatchedRecords(const std::vector<Record>& records, const std::vector<int>& ids) {
    if (ids.empty()) {
        std::cout << "  No matching records found.\n";
        return;
    }

    std::cout << "  Record IDs: [";
    for (size_t i = 0; i < ids.size(); ++i) {
        std::cout << ids[i] << (i + 1 < ids.size() ? ", " : "");
    }
    std::cout << "]\n";

    for (int id : ids) {
        std::cout << "  -> " << records[id - 1].toString() << "\n";
    }
}

void executeQueries(const std::vector<Record>& records, const ChainedHashTable& hashTable, const InvertedIndex& invertedIndex) {
    std::cout << "\n=== TASKS A, B, AND C EXECUTION ===\n";

    // Task A: Find record by key K and output its bucket index
    std::cout << "Enter key K to search in Hash Table: ";
    std::string rawKey;
    std::getline(std::cin, rawKey);
    std::string keyK = toLowerTrimmed(rawKey);

    auto [foundRecord, bucketIndex] = hashTable.search(keyK);
    if (foundRecord != nullptr) {
        std::cout << "[Task A] Key '" << keyK << "' found in bucket [" << bucketIndex << "].\n";
        std::cout << "         " << foundRecord->toString() << "\n";
    }
    else {
        std::cout << "[Task A] Key '" << keyK << "' NOT found (target bucket [" << bucketIndex << "]).\n";
    }

    // Input words w1 and w2
    std::string rawW1, rawW2;
    std::cout << "\nEnter word w1: ";
    std::getline(std::cin, rawW1);
    std::string w1 = toLowerTrimmed(rawW1);

    std::cout << "Enter word w2: ";
    std::getline(std::cin, rawW2);
    std::string w2 = toLowerTrimmed(rawW2);

    // Posting lists are already sorted in ascending order of record ID
    std::vector<int> list1 = invertedIndex.getPostingList(w1);
    std::vector<int> list2 = invertedIndex.getPostingList(w2);

    // Task B: Union (OR) — records containing at least one of w1, w2
    std::vector<int> unionIds;
    std::set_union(list1.begin(), list1.end(),
        list2.begin(), list2.end(),
        std::back_inserter(unionIds));

    std::cout << "\n[Task B] Records containing at least one word ('" << w1 << "' OR '" << w2 << "'):\n";
    printMatchedRecords(records, unionIds);

    // Task C: Intersection (AND) — records containing both w1 and w2
    std::vector<int> intersectIds;
    std::set_intersection(list1.begin(), list1.end(),
        list2.begin(), list2.end(),
        std::back_inserter(intersectIds));

    std::cout << "\n[Task C] Records containing both words ('" << w1 << "' AND '" << w2 << "'):\n";
    printMatchedRecords(records, intersectIds);
}

void testGenerator(CoinBitGenerator& rng, int sampleSize, int intervalsCount) {
    std::cout << "\n=== GENERATOR VALIDATION (N = " << sampleSize << ", " << intervalsCount << " intervals) ===\n";

    std::vector<double> samples(sampleSize);
    std::vector<int> observed(intervalsCount, 0);

    double sum = 0.0;
    for (int i = 0; i < sampleSize; ++i) {
        double x = rng.nextDouble();
        samples[i] = x;
        sum += x;

        int bin = static_cast<int>(x * intervalsCount);
        if (bin >= intervalsCount) bin = intervalsCount - 1;
        observed[bin]++;
    }

    // Sample mean and unbiased sample variance
    double mean = sum / sampleSize;
    double sumSqDiff = 0.0;
    for (double x : samples) {
        double diff = x - mean;
        sumSqDiff += diff * diff;
    }
    double variance = sumSqDiff / (sampleSize - 1);

    // Theoretical values for continuous uniform distribution U(0, 1)
    double theoreticalMean = 0.5;
    double theoreticalVariance = 1.0 / 12.0;

    // Pearson's chi-squared goodness-of-fit test
    double expected = static_cast<double>(sampleSize) / intervalsCount; // 100.0
    double chiSquare = 0.0;

    std::cout << std::fixed;
    std::cout << "Interval distribution:\n";
    for (int i = 0; i < intervalsCount; ++i) {
        double left = static_cast<double>(i) / intervalsCount;
        double right = static_cast<double>(i + 1) / intervalsCount;
        double diff = observed[i] - expected;
        chiSquare += (diff * diff) / expected;

        std::cout << "  [" << std::setprecision(1) << left << "; " << right << "): "
            << "observed = " << std::setw(3) << observed[i]
            << ", expected = " << expected << "\n";
    }

    int df = intervalsCount - 1;       // 9 degrees of freedom
    double criticalValue = 16.919;     // critical value for alpha = 0.05, df = 9

    std::cout << std::setprecision(6);
    std::cout << "\nSample mean:        " << mean << " (theoretical: " << theoreticalMean << ")\n";
    std::cout << "Sample variance:    " << variance << " (theoretical: " << theoreticalVariance << ")\n";
    std::cout << std::setprecision(4) << "Chi-square stat:    " << chiSquare << "\n";
    std::cout << std::setprecision(3) << "Critical chi2(0.05, " << df << "): " << criticalValue << "\n";

    if (chiSquare < criticalValue) {
        std::cout << "Conclusion: chi2 < chi2_crit — uniform distribution hypothesis is NOT rejected.\n";
    }
    else {
        std::cout << "Conclusion: chi2 >= chi2_crit — uniform distribution hypothesis IS rejected.\n";
    }
}

int main() {
    CoinBitGenerator rng;

    // Vocabulary of 15 words (3-8 lowercase Latin letters)
    std::vector<std::string> vocabulary = {
        "alpha", "binary", "cache", "delta", "engine",
        "filter", "graph", "hash", "index", "kernel",
        "logic", "matrix", "node", "query", "vector"
    };

    const int recordsCount = 40;
    std::vector<Record> records = generateRecords(rng, vocabulary, recordsCount);

    std::cout << "=== GENERATED RECORDS (40 items) ===\n";
    for (const auto& rec : records) {
        std::cout << rec.toString() << "\n";
    }
    std::cout << "\n";

    // Build Hash Table and Inverted Index
    ChainedHashTable hashTable(32);
    InvertedIndex invertedIndex(vocabulary);

    for (const auto& rec : records) {
        hashTable.insert(rec);
        invertedIndex.addRecord(rec);
    }

    hashTable.print();
    invertedIndex.print();

    // Tasks A, B, and C
    executeQueries(records, hashTable, invertedIndex);

    // Generator statistical check on 1000 numbers
    testGenerator(rng, 1000, 10);

    return 0;
}