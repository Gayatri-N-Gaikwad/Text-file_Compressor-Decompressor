# Huffman Coding Text File Compressor & Decompressor

A high-performance, command-line interface (CLI) utility written in modern C++ that implements lossless, bit-level data compression using the Huffman Coding algorithm. This tool features true binary bit-packing, deterministic tree serialization/deserialization, and precise padding bit handling, making it a production-ready demonstration of systems-level programming.

---

## Key Features

*   **True Binary Bit-Packing**: Encoded bit sequences are packed into raw binary bytes using bitwise operations (`<<`, `>>`, `|`, `&`) rather than writing strings of `'0'` and `'1'` characters, achieving real file size reduction.
*   **Deterministic Tree Recreation**: Tie-breaking during min-heap construction is resolved using unique node IDs assigned to leaf and internal nodes, guaranteeing that compression and decompression build identical tree structures.
*   **Header Serialization**: The character frequency table is serialized and embedded directly within the compressed file's header, enabling dynamic tree reconstruction during decompression.
*   **Precise Padding Handling**: Unused bits in the final byte are calculated and stored in the header, preventing trailing junk bytes or incorrect character decoding upon decompression.
*   **High Performance**: Processes standard text files in sub-10ms (with code execution times ~1ms) and achieves ~43% space savings on typical natural language texts.
*   **Zero Dependencies**: Relies exclusively on C++17 standard library components.

---

## How It Works (Under the Hood)

The utility operates on a classic Huffman Coding pipeline augmented with byte alignment logic:

```
[Input Text File] 
       │
       ▼ (Pass 1)
[Frequency Mapping] ──► [Deterministic Priority Queue] ──► [Huffman Tree]
       │                                                         │
       ▼ (Pass 2)                                                ▼
[Bit-Packing Loop] ◄────────────────────────────────────── [Prefix Codes]
       │
       ▼ (Byte alignment & Header write)
[Compressed Binary]
```

1.  **Frequency Map Generation**: The input file is read into memory, and a mapping of character byte values to their frequencies is generated.
2.  **Deterministic Priority Queue**: Nodes are queued in a min-heap. To guarantee deterministic tree shapes across compilers and hash map structures, nodes are assigned sequential IDs and ordered totals.
3.  **Huffman Tree Generation**: Nodes are iteratively merged into parent nodes.
4.  **Bit-Packing**: Each character is mapped to its prefix code. Bits are accumulated into a buffer and written out as `unsigned char` bytes. The final byte is padded to the LSB, and the padding count is recorded in the header.
5.  **Decompression**: The header's frequency table and padding byte count are read, the identical tree is reconstructed, and the bitstream is traversed to write out the original text byte-for-byte.

---

## Performance Metrics

Tests run on a standard text input (repeated 1,000 times) yielded the following metrics:
*   **Original File Size**: 177,000 bytes (177 KB)
*   **Compressed File Size**: 99,926 bytes (99 KB)
*   **Space Savings**: **43.54%**
*   **Compression Latency**: 9.14 ms
*   **Decompression Latency**: 10.79 ms
*   **Integrity Verification**: Checked using SHA-256 hash comparison (100% Match).

---

## Build & Run Instructions

These instructions are tailored for a Windows PowerShell environment with a modern C++ compiler (`g++` supporting C++17).

### Prerequisites
Make sure `g++` is installed and added to your path:
```powershell
g++ --version
```

### Compilation
Compile the CLI tool from the project root directory:
```powershell
g++ -O3 -std=c++17 src/main.cpp src/Huffman.cpp -o compressor.exe
```

---

## Usage

The application supports two operation flags: `-c` for compression and `-d` for decompression.

### Compress a File
```powershell
.\compressor.exe -c input.txt compressed.bin
```

### Decompress a File
```powershell
.\compressor.exe -d compressed.bin output.txt
```

### Verify Integrity (PowerShell Checksum)
```powershell
(Get-FileHash input.txt).Hash -eq (Get-FileHash output.txt).Hash
```
*If output is `True`, the decompression is mathematically lossless and identical.*

---

## Project Structure

```
Text-file_Compressor-Decompressor/
├── include/
│   └── Huffman.h       # Node structure & Huffman class declarations
├── src/
│   ├── Huffman.cpp     # Tree building, bit-packing, and I/O implementations
│   └── main.cpp        # Driver code with argument parsing & performance timers
└── README.md           # Documentation
```

---

## Author

*   **Gayatri Gaikwad**
*   **Email**: [gayatrig009@gmail.com](mailto:gayatrig009@gmail.com)
*   **LinkedIn**: [Gayatri Gaikwad](https://www.linkedin.com/in/gayatri-gaikwad-placeholder)
