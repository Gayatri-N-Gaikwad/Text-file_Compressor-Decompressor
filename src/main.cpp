#include <iostream>
#include <fstream>
#include <chrono>
#include <iomanip>
#include "../include/Huffman.h"

// Prints CLI usage instructions.
void printUsage(const char* progName) {
    std::cout << "Huffman Encoder/Decoder CLI Utility\n"
              << "Usage:\n"
              << "  Compression:   " << progName << " -c <input_file> <output_file>\n"
              << "  Decompression: " << progName << " -d <input_file> <output_file>\n";
}

// Helper utility to safely query a file's size in bytes.
std::streamsize getFileSize(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return -1;
    }
    return file.tellg();
}

int main(int argc, char* argv[]) {
    // We expect exactly 4 arguments: ./compressor <mode> <input> <output>
    if (argc != 4) {
        printUsage(argv[0]);
        return 1;
    }

    std::string mode = argv[1];
    std::string inputPath = argv[2];
    std::string outputPath = argv[3];

    Huffman huffman;

    if (mode == "-c") {
        std::cout << "Starting compression of " << inputPath << "..." << std::endl;
        std::streamsize originalSize = getFileSize(inputPath);
        if (originalSize == -1) {
            std::cerr << "Error: Cannot open/find input file: " << inputPath << std::endl;
            return 1;
        }

        auto start = std::chrono::high_resolution_clock::now();
        if (!huffman.compress(inputPath, outputPath)) {
            std::cerr << "Compression process failed." << std::endl;
            return 1;
        }
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> duration = end - start;

        std::streamsize compressedSize = getFileSize(outputPath);
        if (compressedSize == -1) {
            std::cerr << "Error: Compressed file output was not generated properly." << std::endl;
            return 1;
        }

        double spaceSavings = 0.0;
        if (originalSize > 0) {
            spaceSavings = 100.0 * (1.0 - (static_cast<double>(compressedSize) / originalSize));
        }

        std::cout << "\nCompression completed successfully!" << std::endl;
        std::cout << "Original size:   " << originalSize << " bytes" << std::endl;
        std::cout << "Compressed size: " << compressedSize << " bytes" << std::endl;
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Space savings:   " << spaceSavings << "%" << std::endl;
        std::cout << "Time elapsed:    " << duration.count() << " ms" << std::endl;

    } else if (mode == "-d") {
        std::cout << "Starting decompression of " << inputPath << "..." << std::endl;
        std::streamsize compressedSize = getFileSize(inputPath);
        if (compressedSize == -1) {
            std::cerr << "Error: Cannot open/find compressed file: " << inputPath << std::endl;
            return 1;
        }

        auto start = std::chrono::high_resolution_clock::now();
        if (!huffman.decompress(inputPath, outputPath)) {
            std::cerr << "Decompression process failed." << std::endl;
            return 1;
        }
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> duration = end - start;

        std::streamsize decompressedSize = getFileSize(outputPath);
        if (decompressedSize == -1) {
            std::cerr << "Error: Decompressed file output was not generated properly." << std::endl;
            return 1;
        }

        std::cout << "\nDecompression completed successfully!" << std::endl;
        std::cout << "Compressed size:   " << compressedSize << " bytes" << std::endl;
        std::cout << "Decompressed size: " << decompressedSize << " bytes" << std::endl;
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Time elapsed:      " << duration.count() << " ms" << std::endl;

    } else {
        std::cerr << "Error: Invalid operation flag '" << mode << "'." << std::endl;
        printUsage(argv[0]);
        return 1;
    }

    return 0;
}
