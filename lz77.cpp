#include <iostream>
#include <vector>
#include <string>
#include <tuple>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cerrno>
#include <regex>

using namespace std;

vector<tuple<int, int, char>> lz77Compress(const string& data, int windowSize = 15, int lookaheadSize = 15) {
    vector<tuple<int, int, char>> result;
    int n = data.size();
    int i = 0;

    while (i < n) {
        int best_offset = 0;
        int best_length = 0;
        int window_start = max(0, i - windowSize);

        for (int j = i - 1; j >= window_start; --j) {
            if (data[j] != data[i]) continue;

            int current_length = 0;
            while ((i + current_length < n) &&
                (j + current_length < i) &&
                (current_length < lookaheadSize) &&
                (data[i + current_length] == data[j + current_length])) {
                current_length++;
            }

            if (current_length > best_length ||
                (current_length == best_length && current_length > 0 && (i - j) < best_offset)) {
                best_length = current_length;
                best_offset = i - j;
            }

            if (best_length == lookaheadSize) break;
        }

        char next_char = (i + best_length < n) ? data[i + best_length] : '\0';
        result.emplace_back(best_offset, best_length, next_char);
        i += best_length + 1;
    }
    return result;
}

string lz77Decompress(const vector<tuple<int, int, char>>& compressed) {
    string data;
    for (const auto& t : compressed) {
        int offset = get<0>(t);
        int length = get<1>(t);
        char ch = get<2>(t);

        if (length > 0) {
            int start_idx = data.size() - offset;
            if (start_idx >= 0) {
                for (int i = 0; i < length && (start_idx + i) < data.size(); ++i) {
                    data += data[start_idx + i];
                }
            }
        }
        if (ch != '\0') data += ch;
    }
    return data;
}

string readFileToString(const string& filename) {
    ifstream file(filename, ios::in);
    if (!file.is_open()) {
        perror(("Ошибка: не удалось открыть входной файл " + filename + " (пожалуйста, создайте его вручную и запишите в него содержимое)").c_str());
        return "";
    }

    stringstream ss;
    ss << file.rdbuf();
    file.close();
    return ss.str();
}

void writeCompressedToFile(const vector<tuple<int, int, char>>& compressed, const string& filename) {
    ofstream file(filename, ios::out);
    if (!file.is_open()) {
        perror(("Ошибка: не удалось открыть выходной файл " + filename).c_str());
        return;
    }

    for (size_t i = 0; i < compressed.size(); ++i) {
        const auto& t = compressed[i];
        int o = get<0>(t);
        int l = get<1>(t);
        char c = get<2>(t);

        if (i > 0) file << " ";
        if (c == '\0') {
            file << "(" << o << "," << l << "," << "EOF" << ")";
        }
        else {
            file << "(" << o << "," << l << "," << c << ")";
        }
    }

    file.close();
    cout << "\nРезультат сжатия успешно записан в файл " << filename << endl;
}

vector<tuple<int, int, char>> parseCompressedFile(const string& filename) {
    vector<tuple<int, int, char>> result;
    string content = readFileToString(filename);
    if (content.empty()) return result;

    regex pattern(R"(\((\d+),(\d+),([^)]*)\))");
    smatch matches;

    auto it = content.cbegin();
    while (regex_search(it, content.cend(), matches, pattern)) {
        if (matches.size() == 4) {
            int o = stoi(matches[1]);
            int l = stoi(matches[2]);
            string c_str = matches[3];
            char c = (c_str == "EOF") ? '\0' : c_str[0];
            result.emplace_back(o, l, c);
        }
        it = matches.suffix().first;
    }

    return result;
}

int main() {
    const string input_filename = "input.txt";
    const string compressed_filename = "compressed_output.txt";
    const string decompressed_filename = "decompressed_output.txt";

    // ===================== Процесс сжатия =====================
    cout << "=== Начало сжатия ===" << endl;
    string file_content = readFileToString(input_filename);
    if (file_content.empty()) {
        cout << "Сжатие не удалось: не удалось прочитать входной файл." << endl;
        return 1;
    }
    cout << "Чтение успешно завершено, содержимое: \"" << file_content << "\"" << endl;

    vector<tuple<int, int, char>> compressed_data = lz77Compress(file_content);
    cout << "\nСжатие завершено! Результат:" << endl;
    for (const auto& t : compressed_data) {
        cout << "(" << get<0>(t) << "," << get<1>(t) << "," << get<2>(t) << ") ";
    }
    cout << "\nКоличество триплетов после сжатия: " << compressed_data.size() << endl;

    writeCompressedToFile(compressed_data, compressed_filename);

    // ===================== Процесс декомпрессии =====================
    cout << "\n\n=== Начало декомпрессии ===" << endl;
    vector<tuple<int, int, char>> parsed_data = parseCompressedFile(compressed_filename);
    if (parsed_data.empty()) {
        cout << "Декомпрессия не удалось: не удалось разобрать сжатый файл." << endl;
        return 1;
    }
    cout << "Разбор сжатого файла успешно завершен, всего " << parsed_data.size() << " триплетов." << endl;

    string decompressed_content = lz77Decompress(parsed_data);
    cout << "\nДекомпрессия завершена! Результат:" << endl;
    cout << "Декомпрессированное содержимое: \"" << decompressed_content << "\"" << endl;

    ofstream out(decompressed_filename);
    if (out.is_open()) {
        out << decompressed_content;
        out.close();
        cout << "\nРезультат декомпрессии записан в файл " << decompressed_filename << endl;
    }
    else {
        perror(("Ошибка: не удалось записать в файл декомпрессии " + decompressed_filename).c_str());
    }

    cout << "\n=== Процесс завершен ===" << endl;
    return 0;
}
