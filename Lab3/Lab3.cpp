// Lab3.cpp : Lamport One-Time Authentication Implementation
//

#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>

using namespace std;

// Cryptographic hash function (SHA256-like with bit rotations)
string sha256Hash(const string& str) {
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

class Server {
private:
    string lastProof; // Last received proof (starts with H^S(w))
    bool initialized;

public:
    Server() : initialized(false) {
        cout << "[SERVER] Server initialized" << endl;
    }

    void registerPublicKey(const string& key) {
        lastProof = key;
        initialized = true;
        cout << "[SERVER] Received public key (y = H^S(w)): " << key.substr(0, 16) << "..." << endl;
    }

    bool authenticate(const string& proof) {
        cout << "\n[SERVER] Attempting authentication..." << endl;
        cout << "[SERVER] Received proof: " << proof.substr(0, 16) << "..." << endl;

        // Hash the proof once and compare with last stored proof
        string hashedProof = sha256Hash(proof);
        cout << "[SERVER] Hashed proof: " << hashedProof.substr(0, 16) << "..." << endl;
        cout << "[SERVER] Last proof:   " << lastProof.substr(0, 16) << "..." << endl;

        if (hashedProof == lastProof) {
            lastProof = proof; // Update to current proof for next authentication
            cout << "[SERVER] Authentication SUCCESSFUL!" << endl;
            return true;
        } else {
            cout << "[SERVER] Authentication FAILED!" << endl;
            return false;
        }
    }
};


class Client {
private:
    string secret; // w (the secret)
    string publicKey; // y = H^S(w)
    int hashCount; // S (number of times to hash)
    int currentIteration; // Current authentication iteration

public:
    Client(const string& w, int S) : secret(w), hashCount(S), currentIteration(0) {
        cout << "\n[CLIENT] Client initialized with secret: " << secret << endl;
        cout << "[CLIENT] Hash iterations (S): " << S << endl;

        // Generate public key by hashing S times
        cout << "[CLIENT] Generating public key (y = H^S(w))..." << endl;
        string current = secret;
        for (int i = 0; i < hashCount; i++) {
            current = sha256Hash(current);
            if (i == 0 || i == hashCount - 1) {
                cout << "[CLIENT]   Iteration " << (i + 1) << ": " << current.substr(0, 16) << "..." << endl;
            }
        }
        publicKey = current;
        cout << "[CLIENT] Final public key (y = H^S(w)): " << publicKey.substr(0, 16) << "..." << endl;
    }

    string getPublicKey() const {
        return publicKey;
    }

    string generateProof() {
        cout << "\n[CLIENT] Generating authentication proof #" << (currentIteration + 1) << "..." << endl;
        int hashesNeeded = hashCount - 1 - currentIteration;
        cout << "[CLIENT] Computing H^" << hashesNeeded << "(w)..." << endl;

        // Compute H^(S-1-iteration)(w) for authentication
        string current = secret;
        for (int i = 0; i < hashesNeeded; i++) {
            current = sha256Hash(current);
            if (i == 0 || i == hashesNeeded - 1) {
                cout << "[CLIENT]   Iteration " << (i + 1) << ": " << current.substr(0, 16) << "..." << endl;
            }
        }
        cout << "[CLIENT] Authentication proof H^" << hashesNeeded << "(w): " << current.substr(0, 16) << "..." << endl;
        currentIteration++;
        return current;
    }
};

class Attacker {
private:
    string spoofedProof;

public:
    Attacker(const string& attempt) : spoofedProof(attempt) {
        cout << "\n[ATTACKER] Attacker generated spoofed proof: " << attempt.substr(0, 16) << "..." << endl;
    }

    string getSpoofedProof() const {
        return spoofedProof;
    }
};

int main()
{
    cout << "=== Lamport One-Time Authentication ===" << endl;

    // Setup: Client generates secret and public key
    Client client("MySecretPassword123", 5);
    Server server;

    // Registration phase: Client sends public key to server
    cout << "\n--- Registration Phase ---" << endl;
    server.registerPublicKey(client.getPublicKey());

    // Legitimate authentications (multiple sessions with decreasing hash counts)
    cout << "\n--- Legitimate Client Authentication Session 1 (H^4(w)) ---" << endl;
    string legitimateProof1 = client.generateProof();
    bool result1 = server.authenticate(legitimateProof1);
    cout << "[RESULT] Authentication #1: " << (result1 ? "SUCCESS" : "FAILED") << endl;

    cout << "\n--- Legitimate Client Authentication Session 2 (H^3(w)) ---" << endl;
    string legitimateProof2 = client.generateProof();
    bool result2 = server.authenticate(legitimateProof2);
    cout << "[RESULT] Authentication #2: " << (result2 ? "SUCCESS" : "FAILED") << endl;

    cout << "\n--- Legitimate Client Authentication Session 3 (H^2(w)) ---" << endl;
    string legitimateProof3 = client.generateProof();
    bool result3 = server.authenticate(legitimateProof3);
    cout << "[RESULT] Authentication #3: " << (result3 ? "SUCCESS" : "FAILED") << endl;

    // Attack phase: Attacker tries with random key
    cout << "\n--- Attacker's Failed Authentication Attempt with Random Key ---" << endl;
    string randomHash = sha256Hash("AttackerRandomGuess12345");
    Attacker attacker(randomHash);
    bool attackResult = server.authenticate(attacker.getSpoofedProof());
    cout << "[RESULT] Attacker authentication: " << (attackResult ? "SUCCESS" : "FAILED") << endl;

    cout << "\n=== End of Demonstration ===" << endl;

    return 0;
}
