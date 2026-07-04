#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <memory>
#include <queue>
#include <bitset>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <cstdint>
#include <algorithm>
using namespace std;

class HuffmanCompressor {
public:
    vector<uint8_t> compress(const vector<uint8_t>& data) {
        if (data.empty()) return {};

        buildFrequencyTable(data);

        if (frequency_table.size() == 1) {
            return compressSingleCharacter(data);
        }

        buildHuffmanTree();
        codes.clear();
        generateCodes(root, "");

        vector<uint8_t> output;

        output.push_back(static_cast<uint8_t>(frequency_table.size()));
        for (const auto& pair : frequency_table) {
            output.push_back(pair.first);
            for (int i = 0; i < 4; ++i) {
                output.push_back(static_cast<uint8_t>((pair.second >> (i * 8)) & 0xFF));
            }
        }

        string bit_string;
        for (uint8_t byte : data) {
            bit_string += codes[byte];
        }

        uint8_t padding = (8 - (bit_string.length() % 8)) % 8;
        output.push_back(padding);

        for (size_t i = 0; i < bit_string.length(); i += 8) {
            string byte_str = bit_string.substr(i, 8);
            while (byte_str.length() < 8) byte_str += "0";
            output.push_back(static_cast<uint8_t>(bitset<8>(byte_str).to_ulong()));
        }

        return output;
    }

    vector<uint8_t> decompress(const vector<uint8_t>& compressed_data) {
        if (compressed_data.empty()) return {};

        size_t pos = 0;
        int table_size = compressed_data[pos++];

        if (table_size == 1) {
            return decompressSingleCharacter(compressed_data, pos);
        }

        frequency_table.clear();

        for (int i = 0; i < table_size; ++i) {
            uint8_t ch = compressed_data[pos++];
            int freq = 0;
            for (int j = 0; j < 4; ++j) {
                freq |= (compressed_data[pos++] << (j * 8));
            }
            frequency_table[ch] = freq;
        }

        uint8_t padding = compressed_data[pos++];
        buildHuffmanTree();

        string bit_string;
        for (size_t i = pos; i < compressed_data.size(); ++i) {
            bit_string += bitset<8>(compressed_data[i]).to_string();
        }

        if (padding > 0) {
            bit_string = bit_string.substr(0, bit_string.length() - padding);
        }

        vector<uint8_t> output;
        auto current = root;

        for (char bit : bit_string) {
            current = (bit == '0') ? current->left : current->right;
            if (current->isLeaf()) {
                output.push_back(current->character);
                current = root;
            }
        }

        return output;
    }

    string getName() const { return "Huffman"; }

private:
    struct Node {
        uint8_t character;
        int frequency;
        shared_ptr<Node> left, right;
        Node(uint8_t ch, int freq) : character(ch), frequency(freq), left(nullptr), right(nullptr) {}
        Node(int freq, shared_ptr<Node> l, shared_ptr<Node> r)
            : character(0), frequency(freq), left(l), right(r) {}
        bool isLeaf() const { return !left && !right; }
    };

    struct NodeCompare {
        bool operator()(const shared_ptr<Node>& a, const shared_ptr<Node>& b) {
            return a->frequency > b->frequency;
        }
    };

    void buildFrequencyTable(const vector<uint8_t>& data) {
        frequency_table.clear();
        for (uint8_t byte : data) frequency_table[byte]++;
    }

    void buildHuffmanTree() {
        priority_queue<shared_ptr<Node>, vector<shared_ptr<Node>>, NodeCompare> min_heap;
        for (const auto& pair : frequency_table) {
            min_heap.push(make_shared<Node>(pair.first, pair.second));
        }

        if (min_heap.size() == 1) {
            auto single_node = min_heap.top(); min_heap.pop();
            auto dummy_node = make_shared<Node>(0, single_node, nullptr);
            min_heap.push(dummy_node);
        }

        while (min_heap.size() > 1) {
            auto left = min_heap.top(); min_heap.pop();
            auto right = min_heap.top(); min_heap.pop();
            auto parent = make_shared<Node>(left->frequency + right->frequency, left, right);
            min_heap.push(parent);
        }
        root = min_heap.empty() ? nullptr : min_heap.top();
    }

    void generateCodes(shared_ptr<Node> node, const string& code) {
        if (!node) return;
        if (node->isLeaf()) {
            if (node->character != 0) {
                codes[node->character] = code;
            }
        } else {
            generateCodes(node->left, code + "0");
            generateCodes(node->right, code + "1");
        }
    }

    vector<uint8_t> compressSingleCharacter(const vector<uint8_t>& data) {
        vector<uint8_t> output;

        output.push_back(1);

        uint8_t single_char = data[0];
        output.push_back(single_char);
        int freq = data.size();
        for (int i = 0; i < 4; ++i) {
            output.push_back(static_cast<uint8_t>((freq >> (i * 8)) & 0xFF));
        }

        output.push_back(0);

        return output;
    }

    vector<uint8_t> decompressSingleCharacter(const vector<uint8_t>& compressed_data, size_t pos) {
        uint8_t single_char = compressed_data[pos++];

        int freq = 0;
        for (int j = 0; j < 4; ++j) {
            freq |= (compressed_data[pos++] << (j * 8));
        }

        return vector<uint8_t>(freq, single_char);
    }

    map<uint8_t, int> frequency_table;
    map<uint8_t, string> codes;
    shared_ptr<Node> root;
};

class LZWCompressor {
public:
    vector<uint8_t> compress(const vector<uint8_t>& data) {
        auto codes = compressData(data);
        vector<uint8_t> output;

        output.push_back(static_cast<uint8_t>((codes.size() >> 8) & 0xFF));
        output.push_back(static_cast<uint8_t>(codes.size() & 0xFF));

        for (size_t i = 0; i < codes.size(); i += 2) {
            int code1 = codes[i];
            int code2 = (i + 1 < codes.size()) ? codes[i + 1] : 0;
            output.push_back(static_cast<uint8_t>((code1 >> 4) & 0xFF));
            output.push_back(static_cast<uint8_t>(((code1 & 0xF) << 4) | ((code2 >> 8) & 0xF)));
            output.push_back(static_cast<uint8_t>(code2 & 0xFF));
        }

        return output;
    }

    vector<uint8_t> decompress(const vector<uint8_t>& compressed_data) {
        if (compressed_data.size() < 2) return {};

        int num_codes = (compressed_data[0] << 8) | compressed_data[1];
        vector<int> codes;

        for (size_t i = 2; i < compressed_data.size(); i += 3) {
            if (codes.size() >= num_codes) break;
            int byte1 = compressed_data[i], byte2 = compressed_data[i + 1], byte3 = compressed_data[i + 2];
            int code1 = (byte1 << 4) | ((byte2 >> 4) & 0xF);
            int code2 = ((byte2 & 0xF) << 8) | byte3;
            codes.push_back(code1);
            if (codes.size() < num_codes) codes.push_back(code2);
        }

        if (codes.size() > num_codes) codes.resize(num_codes);
        return decompressData(codes);
    }

    string getName() const { return "LZW"; }

private:
    void initializeDictionary() {
        dictionary.clear();
        reverse_dictionary.clear();
        next_code = 0;
        for (int i = 0; i < 256; ++i) {
            vector<uint8_t> ch = {static_cast<uint8_t>(i)};
            dictionary[ch] = next_code;
            reverse_dictionary[next_code] = ch;
            next_code++;
        }
    }

    vector<int> compressData(const vector<uint8_t>& data) {
        initializeDictionary();
        vector<int> output;
        if (data.empty()) return output;

        vector<uint8_t> current_string;
        for (uint8_t byte : data) {
            vector<uint8_t> new_string = current_string;
            new_string.push_back(byte);
            if (dictionary.find(new_string) != dictionary.end()) {
                current_string = new_string;
            } else {
                output.push_back(dictionary[current_string]);
                if (next_code < 4096) dictionary[new_string] = next_code++;
                current_string = {byte};
            }
        }
        if (!current_string.empty()) output.push_back(dictionary[current_string]);
        return output;
    }

    vector<uint8_t> decompressData(const vector<int>& compressed_codes) {
        initializeDictionary();
        vector<uint8_t> output;
        if (compressed_codes.empty()) return output;

        vector<uint8_t> previous = reverse_dictionary[compressed_codes[0]];
        output.insert(output.end(), previous.begin(), previous.end());

        for (size_t i = 1; i < compressed_codes.size(); ++i) {
            int code = compressed_codes[i];
            vector<uint8_t> current;
            if (reverse_dictionary.find(code) != reverse_dictionary.end()) {
                current = reverse_dictionary[code];
            } else {
                current = previous;
                current.push_back(previous[0]);
            }
            output.insert(output.end(), current.begin(), current.end());
            vector<uint8_t> new_entry = previous;
            new_entry.push_back(current[0]);
            if (next_code < 4096) {
                reverse_dictionary[next_code] = new_entry;
                dictionary[new_entry] = next_code++;
            }
            previous = current;
        }
        return output;
    }

    map<vector<uint8_t>, int> dictionary;
    map<int, vector<uint8_t>> reverse_dictionary;
    int next_code;
};

struct CompressionResult {
    string algorithm;
    string filename;
    size_t original_size;
    size_t compressed_size;
    double compression_ratio;
    double space_saving;
    bool decompression_ok;
};

class CompressionComparator {
public:
    void addTestFile(const string& filename, const vector<uint8_t>& data) {
        test_files[filename] = data;
    }

    void runComparison() {
        results.clear();
        HuffmanCompressor huffman;
        LZWCompressor lzw;

        for (const auto& file_pair : test_files) {
            auto huffman_result = testCompressor(huffman, file_pair.first, file_pair.second);
            auto lzw_result = testCompressor(lzw, file_pair.first, file_pair.second);
            results.push_back(huffman_result);
            results.push_back(lzw_result);
        }
    }

    void printResults() const {
        cout << "\nCOMPRESSION RESULTS SUMMARY\n";
        cout << "==================================================\n\n";

        cout << left << setw(10) << "Algo"
             << setw(15) << "File"
             << setw(8) << "Orig"
             << setw(8) << "Comp"
             << setw(8) << "Ratio"
             << setw(10) << "Save %"
             << setw(8) << "OK" << "\n";

        cout << "--------------------------------------------------" << "\n";

        for (const auto& result : results) {
            cout << left << setw(10) << result.algorithm
                 << setw(15) << result.filename
                 << setw(8) << result.original_size
                 << setw(8) << result.compressed_size
                 << setw(8) << fixed << setprecision(3) << result.compression_ratio
                 << setw(10) << setprecision(1) << result.space_saving
                 << setw(8) << (result.decompression_ok ? "YES" : "NO") << "\n";
        }
    }

    void generateAnalysis() const {
        map<string, vector<CompressionResult>> algo_results;
        for (const auto& result : results) {
            algo_results[result.algorithm].push_back(result);
        }

        cout << "\nPERFORMANCE ANALYSIS\n";
        cout << "========================================\n";

        for (const auto& algo_pair : algo_results) {
            double avg_ratio = 0, avg_saving = 0;
            int decomp_success = 0;
            for (const auto& result : algo_pair.second) {
                avg_ratio += result.compression_ratio;
                avg_saving += result.space_saving;
                if (result.decompression_ok) decomp_success++;
            }
            int count = algo_pair.second.size();
            avg_ratio /= count;
            avg_saving /= count;

            cout << "\n" << algo_pair.first << ":\n";
            cout << "  Avg Compression: " << setprecision(1) << avg_saving << "%\n";
            cout << "  Avg Ratio: " << setprecision(3) << avg_ratio << "\n";
            cout << "  Decompression Success: " << decomp_success << "/" << count << "\n";
        }

        cout << "\nKEY FINDINGS:\n";
        cout << "-----------------------------------\n";

        int huffman_wins = 0, lzw_wins = 0, ties = 0;
        for (const auto& result : results) {
            if (result.algorithm == "Huffman") {
                auto lzw_result = find_if(results.begin(), results.end(),
                    [&](const CompressionResult& r) {
                        return r.algorithm == "LZW" && r.filename == result.filename;
                    });
                if (lzw_result != results.end()) {
                    if (result.space_saving > lzw_result->space_saving + 0.1) {
                        cout << "• Huffman wins on " << result.filename << "\n";
                        huffman_wins++;
                    } else if (lzw_result->space_saving > result.space_saving + 0.1) {
                        cout << "• LZW wins on " << result.filename << "\n";
                        lzw_wins++;
                    } else {
                        ties++;
                    }
                }
            }
        }
        cout << "\nTotal: Huffman " << huffman_wins << " wins, LZW " << lzw_wins << " wins, " << ties << " ties\n";
    }

private:
    map<string, vector<uint8_t>> test_files;
    vector<CompressionResult> results;

    template<typename Compressor>
    CompressionResult testCompressor(Compressor& compressor, const string& filename,
                                   const vector<uint8_t>& data) {
        CompressionResult result;
        result.algorithm = compressor.getName();
        result.filename = filename;
        result.original_size = data.size();

        auto compressed = compressor.compress(data);
        result.compressed_size = compressed.size();
        result.compression_ratio = static_cast<double>(compressed.size()) / data.size();
        result.space_saving = (1.0 - result.compression_ratio) * 100.0;

        auto decompressed = compressor.decompress(compressed);
        result.decompression_ok = (decompressed == data);

        return result;
    }
};

vector<uint8_t> generateSingleCharacter() {
    return vector<uint8_t>(5000, 'A');
}

vector<uint8_t> generateSkewedFrequencies() {
    vector<uint8_t> data;
    for (int i = 0; i < 4000; ++i) {
        if (i % 3 == 0) {
            data.push_back('A');
        } else if (i % 3 == 1) {
            data.push_back('B');
        } else {
            data.push_back(static_cast<uint8_t>('C' + (i % 10)));
        }
    }
    return data;
}

vector<uint8_t> generateRandomBiased() {
    vector<uint8_t> data;
    for (int i = 0; i < 3500; ++i) {
        if (rand() % 100 < 60) {
            data.push_back('X');
        } else {
            data.push_back(static_cast<uint8_t>(32 + (rand() % 95)));
        }
    }
    return data;
}

vector<uint8_t> generateRepetitiveData() {
    vector<uint8_t> data;
    string pattern = "ABC123XYZ789";
    for (int i = 0; i < 300; ++i) {
        for (char c : pattern) {
            data.push_back(c);
        }
    }
    return data;
}

vector<uint8_t> generateStructuredText() {
    vector<uint8_t> data;
    string prefixes[] = {"Error: ", "Warning: ", "Info: ", "Debug: "};
    string messages[] = {"file not found", "memory low", "user login", "data saved", "connection lost"};

    for (int i = 0; i < 200; ++i) {
        string entry = prefixes[i % 4] + messages[i % 5] + " at line " + to_string(i) + "\n";
        for (char c : entry) {
            data.push_back(c);
        }
    }
    return data;
}

int main() {
    cout << "Compression Algorithms Comparison - Balanced Test\n";
    cout << "=================================================\n\n";

    srand(42);

    CompressionComparator comparator;

    comparator.addTestFile("single_char", generateSingleCharacter());
    comparator.addTestFile("skewed_freq", generateSkewedFrequencies());
    comparator.addTestFile("random_bias", generateRandomBiased());
    comparator.addTestFile("repetitive", generateRepetitiveData());
    comparator.addTestFile("structured", generateStructuredText());

    cout << "Running comparison...\n";
    comparator.runComparison();
    comparator.printResults();
    comparator.generateAnalysis();

    cout << "\nComparison completed!\n";
    return 0;
}