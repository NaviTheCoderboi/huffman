# Huffman Coding Image Compressor

A C++ implementation of Huffman coding for compressing and decompressing PPM (Portable Pixmap) image files.

## Features

- **Lossless compression** using Huffman coding algorithm
- **PPM image support** (P6 binary format)
- **Custom file format** (.huf) for compressed files
- **Interactive CLI** for easy compression/decompression

## Building

### Prerequisites

- CMake 4.0 or higher
- C++23 compatible compiler

### Build Instructions

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

## Usage

Run the executable and follow the interactive prompts:

```bash
./huffman
```

### Compressing a PPM Image

1. Enter `compress` when prompted for the command
2. Enter the path to your input PPM file (P6 format)
3. Enter the path for the output compressed file

### Decompressing a File

1. Enter `decompress` when prompted for the command
2. Enter the path to your compressed .huf file
3. Enter the path for the output PPM file

## Example

```bash
$ ./huffman
Enter command (compress/decompress): compress
Enter input PPM file: image.ppm
Enter output compressed file: image.huf

$ ./huffman
Enter command (compress/decompress): decompress
Enter input compressed file: image.huf
Enter output PPM file: restored.ppm
```

## File Format

### Input
- **PPM P6 format**: Binary PPM files with header `P6`

### Output
- **Custom HUF1 format**: Compressed binary format with embedded frequency table

## How It Works

1. **Frequency Analysis**: Computes byte frequencies in the PPM pixel data
2. **Tree Construction**: Builds a Huffman tree based on frequencies
3. **Code Generation**: Creates variable-length prefix codes for each byte
4. **Compression**: Encodes pixel data using the generated codes
5. **Storage**: Stores frequency table and compressed bitstream

## Project Structure

```
.
├── src/
│   └── main.cpp          # Main implementation
├── build/                # Build directory
├── CMakeLists.txt        # CMake configuration
└── README.md            # This file
```

## License

This project is open source.