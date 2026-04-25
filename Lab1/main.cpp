#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <map>

using namespace std;

// A Huffman tree node
struct Node {
    char ch;
    int freq;
    Node* left, * right;

    Node(char character, int frequency) {
        ch = character;
        freq = frequency;
        left = right = nullptr;
    }
};

// Comparator for the priority queue (Min-Heap)
struct compare {
    bool operator()(Node* l, Node* r) {
        return l->freq > r->freq;
    }
};

// Traverse the tree to store Huffman Codes in a map
void generateCodes(Node* root, string str, map<char, string>& huffmanCode) {
    if (root == nullptr) return;

    // Leaf node found
    if (!root->left && !root->right) {
        huffmanCode[root->ch] = str;
    }

    generateCodes(root->left, str + "0", huffmanCode);
    generateCodes(root->right, str + "1", huffmanCode);
}

void buildHuffmanTree(string text) {
    // 1. Count frequency of each character
    map<char, int> freq;
    for (char ch : text) {
        freq[ch]++;
    }

    // 2. Create a leaf node for each character and add it to the min-priority queue
    priority_queue<Node*, vector<Node*>, compare> pq;
    for (auto pair : freq) {
        pq.push(new Node(pair.first, pair.second));
    }

    // Special case: Only one unique character
    if (pq.size() == 1) {
        Node* root = pq.top();
        cout << "\nHuffman Codes Table:\n";
        cout << root->ch << " : 0\n";
        cout << "\nEncoded Sentence:\n";
        for (int i = 0; i < text.length(); i++) cout << "0";
        cout << endl;
        return;
    }

    // 3. Iterate until there is only one node in the queue (the root)
    while (pq.size() != 1) {
        Node* left = pq.top(); pq.pop();
        Node* right = pq.top(); pq.pop();

        // Create a new internal node with these two nodes as children
        int sum = left->freq + right->freq;
        Node* newNode = new Node('\0', sum);
        newNode->left = left;
        newNode->right = right;
        pq.push(newNode);
    }

    Node* root = pq.top();

    // 4. Generate codes
    map<char, string> huffmanCode;
    generateCodes(root, "", huffmanCode);

    // 5. Output the results
    cout << "\n--- Huffman Codes Table ---\n";
    for (auto pair : huffmanCode) {
        if (pair.first == ' ') cout << "[Space]";
        else cout << pair.first;
        cout << " : " << pair.second << endl;
    }

    cout << "\n--- Encoded Sentence ---\n";
    string encodedStr = "";
    for (char ch : text) {
        encodedStr += huffmanCode[ch];
    }
    cout << encodedStr << endl;
}

int main() {
    string text;
    cout << "Enter the sentence to encode: ";
    getline(cin, text);

    if (text.empty()) {
        cout << "Input is empty." << endl;
        return 0;
    }

    buildHuffmanTree(text);

    return 0;
}