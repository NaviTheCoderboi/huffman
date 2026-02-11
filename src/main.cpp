#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <queue>
#include <string>
#include <vector>

struct Node {
    uint32_t freq;
    int symbol;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;

    Node(uint32_t f, int s) : freq(f), symbol(s) {
    }
};

struct NodeCmp {
    bool operator()(
        const std::unique_ptr<Node>& a,
        const std::unique_ptr<Node>& b
    ) const {
        return a->freq > b->freq;
    }
};

std::array<std::uint32_t, 256>
computeFrequencies(const std::vector<uint8_t>& data) {
    std::array<std::uint32_t, 256> frequencies{};

    for (uint8_t byte : data) {
        frequencies[byte]++;
    }

    return frequencies;
}

struct PPM {
    int width{};
    int height{};

    int maxval{};

    std::vector<std::uint8_t> pixels;

    std::optional<PPM> static readPPM(const std::string& filename) {
        std::ifstream in(filename, std::ios::binary);
        if (!in)
            return std::nullopt;

        std::string magic;
        in >> magic;
        if (magic != "P6")
            return std::nullopt;

        PPM img;
        in >> img.width >> img.height >> img.maxval;
        in.get();

        img.pixels.resize(img.width * img.height * 3);
        in.read(reinterpret_cast<char*>(img.pixels.data()), img.pixels.size());
        if (!in)
            return std::nullopt;

        return img;
    }
};

std::unique_ptr<Node> buildTree(const std::array<std::uint32_t, 256>& freq) {
    std::priority_queue<
        std::unique_ptr<Node>,
        std::vector<std::unique_ptr<Node>>,
        NodeCmp>
        pq;

    for (int i{0}; i < 256; i++) {
        if (freq[i] > 0)
            pq.push(std::make_unique<Node>(freq[i], i));
    }

    while (pq.size() > 1) {
        auto left{std::move(const_cast<std::unique_ptr<Node>&>(pq.top()))};
        pq.pop();
        auto right{std::move(const_cast<std::unique_ptr<Node>&>(pq.top()))};
        pq.pop();

        auto parent{std::make_unique<Node>(left->freq + right->freq, -1)};
        parent->left = std::move(left);
        parent->right = std::move(right);

        pq.push(std::move(parent));
    }

    return std::move(const_cast<std::unique_ptr<Node>&>(pq.top()));
}

void buildCodes(
    const Node* node,
    std::string& path,
    std::array<std::string, 256>& codes
) {
    if (!node)
        return;

    if (node->symbol != -1) {
        codes[node->symbol] = path;
        return;
    }

    path.push_back('0');
    buildCodes(node->left.get(), path, codes);
    path.pop_back();

    path.push_back('1');
    buildCodes(node->right.get(), path, codes);
    path.pop_back();
}

std::string encode(
    const std::vector<uint8_t>& data,
    const std::array<std::string, 256>& codes
) {
    std::string bits;

    for (uint8_t b : data)
        bits += codes[b];

    return bits;
}

std::vector<uint8_t> decode(const std::string& bits, const Node* root) {
    std::vector<uint8_t> out;
    const Node* cur{root};

    for (char bit : bits) {
        cur = (bit == '0') ? cur->left.get() : cur->right.get();

        if (cur->symbol != -1) {
            out.push_back(static_cast<uint8_t>(cur->symbol));
            cur = root;
        }
    }
    return out;
}

class BitWriter {
    std::vector<std::uint8_t> buffer;
    std::uint8_t currentByte{};
    int bitCount{};

  public:
    void writeBit(bool bit) {
        currentByte <<= 1;

        if (bit)
            currentByte |= 1;

        bitCount++;

        if (bitCount == 8) {
            buffer.push_back(currentByte);
            currentByte = 0;
            bitCount = 0;
        }
    }

    void writeBits(const std::string& bits) {
        for (char bit : bits)
            writeBit(bit == '1');
    }

    void flush() {
        if (bitCount > 0) {
            currentByte <<= (8 - bitCount);
            buffer.push_back(currentByte);
            currentByte = 0;
            bitCount = 0;
        }
    }

    const std::vector<std::uint8_t>& getBuffer() const {
        return buffer;
    }
};

void compress(const std::string& inputFile, const std::string& outputFile) {
    auto imgOpt{PPM::readPPM(inputFile)};
    if (!imgOpt) {
        std::cerr << "Failed to read PPM file: " << inputFile << std::endl;
        return;
    }
    PPM img{*imgOpt};

    auto frequencies{computeFrequencies(img.pixels)};
    auto root{buildTree(frequencies)};

    std::array<std::string, 256> codes{};
    std::string path;
    buildCodes(root.get(), path, codes);

    std::string bits{encode(img.pixels, codes)};

    BitWriter writer;
    writer.writeBits(bits);
    writer.flush();

    std::ofstream out(outputFile, std::ios::binary);
    if (!out) {
        std::cerr << "Failed to open output file: " << outputFile << std::endl;
        return;
    }

    out << "HUF1\n";
    out << img.width << ' ' << img.height << ' ' << img.maxval << '\n';

    for (uint32_t freq : frequencies) {
        out.write(reinterpret_cast<const char*>(&freq), sizeof(freq));
    }

    const auto& buffer{writer.getBuffer()};
    out.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
}

PPM decompress(const std::string& inputFile) {
    std::ifstream in(inputFile, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Failed to open input file: " + inputFile);
    }

    std::string magic;
    std::getline(in, magic);
    if (magic != "HUF1") {
        throw std::runtime_error("Invalid file format: " + inputFile);
    }

    PPM img;
    in >> img.width >> img.height >> img.maxval;
    in.get();

    std::array<std::uint32_t, 256> frequencies{};
    for (uint32_t& freq : frequencies) {
        in.read(reinterpret_cast<char*>(&freq), sizeof(freq));
        if (!in) {
            throw std::runtime_error(
                "Failed to read frequencies from file: " + inputFile
            );
        }
    }

    auto root{buildTree(frequencies)};

    std::vector<uint8_t> compressedData(
        (std::istreambuf_iterator<char>(in)),
        std::istreambuf_iterator<char>()
    );

    std::string bits;
    for (uint8_t byte : compressedData) {
        for (int i = 7; i >= 0; i--) {
            bits.push_back((byte & (1 << i)) ? '1' : '0');
        }
    }

    img.pixels = decode(bits, root.get());
    return img;
}

int main() {
    std::string command;

    std::cout << "Enter command (compress/decompress): ";
    std::cin >> command;

    if (command == "compress") {
        std::string inputFile, outputFile;
        std::cout << "Enter input PPM file: ";
        std::cin >> inputFile;
        std::cout << "Enter output compressed file: ";
        std::cin >> outputFile;

        compress(inputFile, outputFile);
    } else if (command == "decompress") {
        std::string inputFile, outputFile;
        std::cout << "Enter input compressed file: ";
        std::cin >> inputFile;
        std::cout << "Enter output PPM file: ";
        std::cin >> outputFile;

        try {
            PPM img{decompress(inputFile)};

            std::ofstream out(outputFile, std::ios::binary);
            if (!out) {
                throw std::runtime_error(
                    "Failed to open output file: " + outputFile
                );
            }

            out << "P6\n"
                << img.width << ' ' << img.height << '\n'
                << img.maxval << '\n';
            out.write(
                reinterpret_cast<const char*>(img.pixels.data()),
                img.pixels.size()
            );
        } catch (const std::exception& e) {
            std::cerr << e.what() << std::endl;
            return 1;
        }
    } else {
        std::cerr << "Unknown command: " << command << std::endl;
        return 1;
    }

    return 0;
}