#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <cmath>

using namespace std;

class BloomFilter {
private:
    vector<bool> bitArray;
    int arraySize;
    int numHashFunctions;

    // Simplified SHA256-like hash using bit rotations and mathematical operations
    string simpleHash(const string& str) const {
        uint32_t h0 = 0x6a09e667;
        uint32_t h1 = 0xbb67ae85;
        uint32_t h2 = 0x3c6ef372;
        uint32_t h3 = 0xa54ff53a;
        uint32_t h4 = 0x510e527f;
        uint32_t h5 = 0x9b05688c;
        uint32_t h6 = 0x1f83d9ab;
        uint32_t h7 = 0x5be0cd19;

        for (char c : str) {
            h0 = ((h0 << 5) | (h0 >> 27)) ^ c;
            h1 = ((h1 << 7) | (h1 >> 25)) ^ (c * 31);
            h2 = ((h2 << 3) | (h2 >> 29)) ^ (c * 97);
            h3 = ((h3 << 11) | (h3 >> 21)) ^ (c * 17);
            h4 = ((h4 << 13) | (h4 >> 19)) ^ (c * 37);
            h5 = ((h5 << 2) | (h5 >> 30)) ^ (c * 73);
            h6 = ((h6 << 4) | (h6 >> 28)) ^ (c * 11);
            h7 = ((h7 << 6) | (h7 >> 26)) ^ (c * 53);
        }

        stringstream ss;
        ss << hex << setfill('0');
        ss << setw(8) << h0 << setw(8) << h1 << setw(8) << h2 << setw(8) << h3;
        ss << setw(8) << h4 << setw(8) << h5 << setw(8) << h6 << setw(8) << h7;
        return ss.str();
    }

    int hash1(const string& str) const {
        string hash = simpleHash(str);
        return stoul(hash.substr(0, 8), nullptr, 16) % arraySize;
    }

    int hash2(const string& str) const {
        string hash = simpleHash(str);
        return stoul(hash.substr(8, 8), nullptr, 16) % arraySize;
    }

    int hash3(const string& str) const {
        string hash = simpleHash(str);
        return stoul(hash.substr(16, 8), nullptr, 16) % arraySize;
    }

public:
    BloomFilter(int size, int numHashes) : arraySize(size), numHashFunctions(numHashes) {
        bitArray.resize(size, false);
        cout << "[LOG] Bloom Filter initialized: size=" << size << ", hash functions=" << numHashes << endl;
    }

    void insert(const string& element) {
        cout << "\n[INSERT] Adding element: \"" << element << "\"" << endl;
        cout << "  Hash output: " << simpleHash(element) << endl;
        int pos1 = hash1(element);
        int pos2 = hash2(element);
        int pos3 = hash3(element);
        bitArray[pos1] = true;
        cout << "  Set bit at position: " << pos1 << endl;
        bitArray[pos2] = true;
        cout << "  Set bit at position: " << pos2 << endl;
        bitArray[pos3] = true;
        cout << "  Set bit at position: " << pos3 << endl;
    }

    bool lookup(const string& element) const {
        cout << "\n[LOOKUP] Checking element: \"" << element << "\"" << endl;
        cout << "  Hash output: " << simpleHash(element) << endl;
        int pos1 = hash1(element);
        int pos2 = hash2(element);
        int pos3 = hash3(element);
        bool result1 = bitArray[pos1];
        bool result2 = bitArray[pos2];
        bool result3 = bitArray[pos3];

        cout << "  Bit at position " << pos1 << ": " << (result1 ? "SET" : "NOT SET") << endl;
        cout << "  Bit at position " << pos2 << ": " << (result2 ? "SET" : "NOT SET") << endl;
        cout << "  Bit at position " << pos3 << ": " << (result3 ? "SET" : "NOT SET") << endl;

        bool result = result1 && result2 && result3;
        if (result) {
            cout << "  Result: POSSIBLY IN SET (may be false positive)" << endl;
        }
        else {
            cout << "  Result: DEFINITELY NOT IN SET" << endl;
        }
        return result;
    }

    void printBitArray() const {
        cout << "\n[BIT ARRAY] Current state: ";
        for (int i = 0; i < arraySize; i++) {
            cout << (bitArray[i] ? "1" : "0");
        }
        cout << endl;
    }
};

int main()
{
    cout << "=== Bloom Filter Demonstration ===" << endl;

    BloomFilter bf(32, 3);

    cout << "\n--- Phase 1: Insert Elements ---" << endl;
    bf.insert("apple");
    bf.insert("banana");
    bf.insert("cherry");

    bf.printBitArray();

    cout << "\n--- Phase 2: Lookup Known Elements ---" << endl;
    bf.lookup("apple");
    bf.lookup("banana");

    cout << "\n--- Phase 3: Lookup Unknown Elements ---" << endl;
    bf.lookup("grape");
    bf.lookup("orange");


    bf.printBitArray();

    cout << "\n=== End of Demonstration ===" << endl;

    return 0;
}
