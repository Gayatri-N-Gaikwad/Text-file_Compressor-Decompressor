#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <string>
#include <unordered_map>
#include <cstdint>

// Representation of a node in the Huffman Tree.
struct HuffmanNode {
    uint8_t data;
    uint32_t freq;
    uint32_t id; // Unique ID for deterministic ordering
    HuffmanNode* left;
    HuffmanNode* right;

    HuffmanNode(uint8_t d, uint32_t f, uint32_t i)
        : data(d), freq(f), id(i), left(nullptr), right(nullptr) {}
};

// Custom comparator to order nodes in a min-heap.
// Resolves ties deterministically based on character value.
struct CompareNodes {
    bool operator()(const HuffmanNode* a, const HuffmanNode* b) const {
        if (a->freq != b->freq) {
            return a->freq > b->freq;
        }
        return a->id > b->id;
    }
};

class Huffman {
public:
    Huffman();
    ~Huffman();

    // Compresses the input file and writes the packed binary output to the target destination.
    bool compress(const std::string& inputFilePath, const std::string& outputFilePath);

    // Decompresses a previously packed binary file back to its original text/binary content.
    bool decompress(const std::string& inputFilePath, const std::string& outputFilePath);

private:
    HuffmanNode* root;
    std::unordered_map<uint8_t, std::string> huffmanCodes;

    // Helper functions for building, traversing, and deallocating the tree.
    void buildTree(const std::unordered_map<uint8_t, uint32_t>& frequencies);
    void generateCodes(HuffmanNode* node, const std::string& code);
    void clearTree(HuffmanNode* node);
};

#endif // HUFFMAN_H
