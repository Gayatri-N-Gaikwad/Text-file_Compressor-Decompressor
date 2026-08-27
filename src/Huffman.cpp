#include "../include/Huffman.h"
#include <queue>
#include <vector>
#include <fstream>
#include <iostream>
#include <algorithm>

Huffman::Huffman() : root(nullptr) {}

Huffman::~Huffman() {
    clearTree(root);
}

void Huffman::clearTree(HuffmanNode* node) {
    if (node) {
        clearTree(node->left);
        clearTree(node->right);
        delete node;
    }
}

void Huffman::buildTree(const std::unordered_map<uint8_t, uint32_t>& frequencies) {
    // Copy and sort the frequency map to guarantee deterministic node ID assignment
    std::vector<std::pair<uint8_t, uint32_t>> sortedFreqs(frequencies.begin(), frequencies.end());
    std::sort(sortedFreqs.begin(), sortedFreqs.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) {
            return a.second < b.second;
        }
        return a.first < b.first;
    });

    std::priority_queue<HuffmanNode*, std::vector<HuffmanNode*>, CompareNodes> pq;
    uint32_t nextId = 0;

    for (const auto& pair : sortedFreqs) {
        pq.push(new HuffmanNode(pair.first, pair.second, nextId++));
    }

    if (pq.empty()) {
        root = nullptr;
        return;
    }

    // Edge case: single unique character in the file
    if (pq.size() == 1) {
        HuffmanNode* singleNode = pq.top();
        pq.pop();
        // Create a dummy root node with the single character on the left branch (code '0')
        root = new HuffmanNode(0, singleNode->freq, nextId++);
        root->left = singleNode;
        return;
    }

    // standard Huffman tree construction
    while (pq.size() > 1) {
        HuffmanNode* leftNode = pq.top();
        pq.pop();
        HuffmanNode* rightNode = pq.top();
        pq.pop();

        // Create an internal parent node with frequency equal to sum of child frequencies
        HuffmanNode* parent = new HuffmanNode(0, leftNode->freq + rightNode->freq, nextId++);
        parent->left = leftNode;
        parent->right = rightNode;

        pq.push(parent);
    }

    root = pq.top();
}

void Huffman::generateCodes(HuffmanNode* node, const std::string& code) {
    if (!node) return;

    // Leaf node contains actual data
    if (!node->left && !node->right) {
        huffmanCodes[node->data] = code;
        return;
    }

    generateCodes(node->left, code + "0");
    generateCodes(node->right, code + "1");
}

bool Huffman::compress(const std::string& inputFilePath, const std::string& outputFilePath) {
    // Reset state from any previous run
    clearTree(root);
    root = nullptr;
    huffmanCodes.clear();

    // Read input file into memory in binary mode
    std::ifstream inFile(inputFilePath, std::ios::binary | std::ios::ate);
    if (!inFile.is_open()) {
        std::cerr << "Error: Could not open input file: " << inputFilePath << std::endl;
        return false;
    }

    std::streamsize fileSize = inFile.tellg();
    inFile.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(fileSize);
    if (fileSize > 0) {
        inFile.read(reinterpret_cast<char*>(buffer.data()), fileSize);
    }
    inFile.close();

    // Compute byte frequencies
    std::unordered_map<uint8_t, uint32_t> frequencies;
    for (uint8_t byte : buffer) {
        frequencies[byte]++;
    }

    // Open output file in binary mode
    std::ofstream outFile(outputFilePath, std::ios::binary);
    if (!outFile.is_open()) {
        std::cerr << "Error: Could not create output file: " << outputFilePath << std::endl;
        return false;
    }

    // 1. Write Magic Bytes
    outFile.write("HUF", 3);

    // 2. Write placeholder for padding bit count (to be updated later)
    std::streampos paddingPos = outFile.tellp();
    uint8_t paddingPlaceholder = 0;
    outFile.write(reinterpret_cast<const char*>(&paddingPlaceholder), 1);

    // 3. Write number of unique characters (frequency map size)
    uint16_t uniqueCharCount = static_cast<uint16_t>(frequencies.size());
    outFile.write(reinterpret_cast<const char*>(&uniqueCharCount), 2);

    // If the file is empty, we are done
    if (fileSize == 0) {
        outFile.close();
        return true;
    }

    // 4. Write Frequency Map (each entry: 1 byte char + 4 bytes frequency)
    for (const auto& pair : frequencies) {
        outFile.write(reinterpret_cast<const char*>(&pair.first), 1);
        outFile.write(reinterpret_cast<const char*>(&pair.second), 4);
    }

    // Build the tree and generate paths
    buildTree(frequencies);
    generateCodes(root, "");

    // 5. Pack bits and write to file
    uint8_t currentByte = 0;
    int bitCount = 0;

    for (uint8_t byte : buffer) {
        const std::string& code = huffmanCodes[byte];
        for (char bit : code) {
            currentByte <<= 1;
            if (bit == '1') {
                currentByte |= 1;
            }
            bitCount++;

            // If we have packed 8 bits, write the byte to file
            if (bitCount == 8) {
                outFile.put(currentByte);
                currentByte = 0;
                bitCount = 0;
            }
        }
    }

    // Handle any remaining bits in the final byte
    uint8_t paddingBits = 0;
    if (bitCount > 0) {
        paddingBits = static_cast<uint8_t>(8 - bitCount);
        // Shift remaining bits to the most significant positions
        currentByte <<= paddingBits;
        outFile.put(currentByte);
    }

    // Go back and update the padding byte in the header
    outFile.seekp(paddingPos);
    outFile.write(reinterpret_cast<const char*>(&paddingBits), 1);

    outFile.close();
    return true;
}

bool Huffman::decompress(const std::string& inputFilePath, const std::string& outputFilePath) {
    // Reset state from any previous run
    clearTree(root);
    root = nullptr;
    huffmanCodes.clear();

    std::ifstream inFile(inputFilePath, std::ios::binary);
    if (!inFile.is_open()) {
        std::cerr << "Error: Could not open compressed file: " << inputFilePath << std::endl;
        return false;
    }

    // 1. Read and verify Magic Bytes
    char magic[3];
    inFile.read(magic, 3);
    if (inFile.gcount() != 3 || magic[0] != 'H' || magic[1] != 'U' || magic[2] != 'F') {
        std::cerr << "Error: Invalid compressed file format (missing HUF magic bytes)." << std::endl;
        return false;
    }

    // 2. Read padding bits count
    uint8_t paddingBits = 0;
    inFile.read(reinterpret_cast<char*>(&paddingBits), 1);

    // 3. Read unique character count
    uint16_t uniqueCharCount = 0;
    inFile.read(reinterpret_cast<char*>(&uniqueCharCount), 2);

    std::ofstream outFile(outputFilePath, std::ios::binary);
    if (!outFile.is_open()) {
        std::cerr << "Error: Could not create output file: " << outputFilePath << std::endl;
        return false;
    }

    // If there are no unique characters, the file is empty
    if (uniqueCharCount == 0) {
        outFile.close();
        inFile.close();
        return true;
    }

    // 4. Read Frequency Map
    std::unordered_map<uint8_t, uint32_t> frequencies;
    for (uint16_t i = 0; i < uniqueCharCount; ++i) {
        uint8_t byte;
        uint32_t freq;
        inFile.read(reinterpret_cast<char*>(&byte), 1);
        inFile.read(reinterpret_cast<char*>(&freq), 4);
        if (inFile.gcount() != 4) {
            std::cerr << "Error: Compressed file is corrupted (incomplete frequency map)." << std::endl;
            return false;
        }
        frequencies[byte] = freq;
    }

    // Rebuild the exact same Huffman tree
    buildTree(frequencies);

    // Read the remaining compressed bitstream bytes
    std::streampos currentPos = inFile.tellg();
    inFile.seekg(0, std::ios::end);
    std::streampos endPos = inFile.tellg();
    inFile.seekg(currentPos, std::ios::beg);
    std::streamsize bitstreamSize = endPos - currentPos;

    std::vector<uint8_t> compressedData(bitstreamSize);
    if (bitstreamSize > 0) {
        inFile.read(reinterpret_cast<char*>(compressedData.data()), bitstreamSize);
    }
    inFile.close();

    // 5. Decode the bitstream back to characters
    HuffmanNode* current = root;
    if (!current) {
        std::cerr << "Error: Decryption tree building failed." << std::endl;
        return false;
    }

    for (size_t i = 0; i < compressedData.size(); ++i) {
        uint8_t byteVal = compressedData[i];
        // The final byte has (8 - paddingBits) valid bits
        int limit = 8;
        if (i == compressedData.size() - 1) {
            limit = 8 - paddingBits;
        }

        for (int bitIdx = 0; bitIdx < limit; ++bitIdx) {
            // Read bits from MSB to LSB
            bool bit = (byteVal >> (7 - bitIdx)) & 1;

            if (!bit) {
                current = current->left;
            } else {
                current = current->right;
            }

            if (!current) {
                std::cerr << "Error: Tree traversal failed. File might be corrupted." << std::endl;
                return false;
            }

            // Leaf node: we found a decoded character
            if (!current->left && !current->right) {
                outFile.put(current->data);
                current = root; // Reset to root for the next character
            }
        }
    }

    outFile.close();
    return true;
}
