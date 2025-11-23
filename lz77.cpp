#include <iostream>
#include <vector>
#include <fstream>
#include <cstdint>
#include <algorithm>

using namespace std;

// LZ77 triple
struct LZ77Token {
    uint16_t offset;
    uint16_t length;
    uint8_t next;
};

// 压缩函数
vector<LZ77Token> lz77_compress(const vector<uint8_t>& data, size_t windowSize) {
    vector<LZ77Token> tokens;

    size_t i = 0;
    while (i < data.size()) {
        size_t bestLength = 0;
        size_t bestOffset = 0;

        // 搜索窗口范围：最多回溯 windowSize
        size_t start = (i > windowSize) ? (i - windowSize) : 0;

        // 在窗口中搜索最长匹配
        for (size_t j = start; j < i; j++) {
            size_t length = 0;
            while (i + length < data.size() && data[j + length] == data[i + length]) {
                length++;
            }
            if (length > bestLength) {
                bestLength = length;
                bestOffset = i - j;
            }
        }

        uint8_t next = (i + bestLength < data.size()) ? data[i + bestLength] : 0;

        tokens.push_back({ (uint16_t)bestOffset, (uint16_t)bestLength, next });

        i += bestLength + 1;
    }

    return tokens;
}

// 解压函数
vector<uint8_t> lz77_decompress(const vector<LZ77Token>& tokens) {
    vector<uint8_t> output;

    for (size_t index = 0; index < tokens.size(); index++) { // 基础 for 循环
        const LZ77Token& t = tokens[index];

        if (t.offset == 0 && t.length == 0) {
            output.push_back(t.next);
        } else {
            size_t start = output.size() - t.offset;

            for (size_t i = 0; i < t.length; i++) {  // 基础 for 循环
                output.push_back(output[start + i]);
            }

            output.push_back(t.next);
        }
    }

    return output;
}
// 读取二进制文件
vector<uint8_t> readFile(const string& filename) {
    ifstream file(filename, ios::binary);
    return vector<uint8_t>((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
}

// 写二进制文件
void writeFile(const string& filename, const vector<uint8_t>& data) {
    ofstream file(filename, ios::binary);
    file.write((char*)data.data(), data.size());
}

// 写压缩结果到文件
void writeCompressed(const string& filename, const vector<LZ77Token>& tokens) {
    ofstream file(filename, ios::binary);
    uint32_t count = tokens.size();
    file.write((char*)&count, sizeof(count));

    for (auto& t : tokens) {
        file.write((char*)&t.offset, sizeof(t.offset));
        file.write((char*)&t.length, sizeof(t.length));
        file.write((char*)&t.next, sizeof(t.next));
    }
}

// 读压缩文件
vector<LZ77Token> readCompressed(const string& filename) {
    ifstream file(filename, ios::binary);

    uint32_t count;
    file.read((char*)&count, sizeof(count));

    vector<LZ77Token> tokens(count);
    for (uint32_t i = 0; i < count; i++) {
        file.read((char*)&tokens[i].offset, sizeof(uint16_t));
        file.read((char*)&tokens[i].length, sizeof(uint16_t));
        file.read((char*)&tokens[i].next, sizeof(uint8_t));
    }
    return tokens;
}

int main() {
    setlocale(LC_ALL, "");

    cout << "请选择操作: 1-压缩  2-解压\n> ";
    int op;
    cin >> op;

    string inFile, outFile;
    cout << "请输入输入文件名: ";
    cin >> inFile;

    cout << "请输入输出文件名: ";
    cin >> outFile;

    if (op == 1) {
        size_t windowSize;
        cout << "请输入窗口大小（如 4096）: ";
        cin >> windowSize;

        auto data = readFile(inFile);
        auto tokens = lz77_compress(data, windowSize);
        writeCompressed(outFile, tokens);

        cout << "压缩完成！共输出 " << tokens.size() << " 个三元组。\n";
    }
    else if (op == 2) {
        auto tokens = readCompressed(inFile);
        auto data = lz77_decompress(tokens);
        writeFile(outFile, data);

        cout << "解压完成！输出文件已写入。\n";
    }
    else {
        cout << "无效操作。\n";
    }

    return 0;
}
