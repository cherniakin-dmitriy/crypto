#include "hamming.h"
#include <vector>
#include <string>
#include <utility>

int calcParityBits(int m) {
    int r = 0;
    while ((1 << r) < (m + r + 1)) ++r;
    return r;
}

std::string encodeHamming(const std::string& data, int blockLen) {
    // For Hamming code with blockLen total bits, find r parity bits needed
    int r = 0;
    while ((1 << r) < blockLen + 1) ++r;

    int m = blockLen - r; // number of data bits

    std::vector<int> code(blockLen + 1, 0); // 1-based indexing
    int j = 0;
    for (int i = 1; i <= blockLen; ++i) {
        if ((i & (i - 1)) == 0) continue; // skip parity bit positions (powers of 2)
        if (j < data.size() && j < m) code[i] = data[j++] - '0';
    }

    // Calculate and set parity bits
    for (int i = 0; i < r; ++i) {
        int p = 1 << i;
        int parity = 0;
        for (int k = 1; k <= blockLen; ++k) {
            if (k & p) parity ^= code[k];
        }
        code[p] = parity;
    }

    std::string encoded;
    for (int i = 1; i <= blockLen; ++i) encoded += (code[i] ? '1' : '0');
    return encoded;
}

std::string introduceError(std::string code, int pos) {
    if (pos >= 0 && pos < code.size()) code[pos] = (code[pos] == '0' ? '1' : '0');
    return code;
}

std::pair<std::string, int> correctHamming(std::string code) {
    int n = code.size();
    int r = 0;
    while ((1 << r) < n + 1) ++r;
    int error = 0;
    for (int i = 0; i < r; ++i) {
        int p = 1 << i;
        int parity = 0;
        for (int k = 1; k <= n; ++k) {
            if (k & p) parity ^= (code[k - 1] - '0');
        }
        if (parity) error += p;
    }
    if (error) code[error - 1] = (code[error - 1] == '0' ? '1' : '0');
    return {code, error};
}
