#include <iostream>
#include <fstream>
#include <string>
#include <array>
#include <iterator>
#include <iomanip>
#include <clocale>

using namespace std;

void printUsage() {
    cout << "Использование:\n";
    cout << "  caesar encrypt <ключ> <входной файл> <выходной файл>\n";
    cout << "  caesar decrypt <ключ> <входной файл> <выходной файл>\n";
    cout << "  caesar bruteforce <файл>\n";
    cout << "  caesar crack <файл>\n";
}

bool parseKey(const string& s, long long& key) {
    try {
        size_t pos = 0;
        key = stoll(s, &pos);
        return pos == s.size();
    }
    catch (...) {
        return false;
    }
}

int normalizeKey(long long key) {
    long long r = key % 26;
    if (r < 0) r += 26;
    return static_cast<int>(r);
}

char shiftChar(char c, int shift) {
    shift %= 26;
    if (shift < 0) shift += 26;

    if (c >= 'A' && c <= 'Z') {
        return static_cast<char>('A' + (c - 'A' + shift) % 26);
    }
    if (c >= 'a' && c <= 'z') {
        return static_cast<char>('a' + (c - 'a' + shift) % 26);
    }
    return c;
}

string transformText(const string& text, int shift) {
    string result;
    result.reserve(text.size());
    for (char c : text) {
        result.push_back(shiftChar(c, shift));
    }
    return result;
}

string encryptText(const string& text, long long key) {
    return transformText(text, normalizeKey(key));
}

string decryptText(const string& text, long long key) {
    int k = normalizeKey(key);
    return transformText(text, (26 - k) % 26);
}

bool readFile(const string& path, string& text) {
    ifstream in(path, ios::binary);
    if (!in) return false;
    text.assign(istreambuf_iterator<char>(in), istreambuf_iterator<char>());
    return true;
}

bool writeFile(const string& path, const string& text) {
    ofstream out(path, ios::binary);
    if (!out) return false;
    out << text;
    return static_cast<bool>(out);
}

void bruteForce(const string& text) {
    for (int key = 0; key < 26; ++key) {
        cout << "key " << setw(2) << setfill(' ') << key << ": ";
        string decrypted = decryptText(text, key);
        cout << decrypted;
        if (decrypted.empty() || decrypted.back() != '\n') {
            cout << '\n';
        }
    }
}

void crack(const string& text) {
    array<long long, 26> count{};
    long long total = 0;

    for (char ch : text) {
        char c = ch;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        if (c >= 'a' && c <= 'z') {
            ++count[c - 'a'];
            ++total;
        }
    }

    if (total == 0) {
        cout << "Найден ключ: 0\n";
        cout << text;
        if (text.empty() || text.back() != '\n') cout << '\n';
        return;
    }

    const array<double, 26> english = {
        8.2, 1.5, 2.8, 4.3, 12.7, 2.2, 2.0, 6.1,
        7.0, 0.15, 0.77, 4.0, 2.4, 6.7, 7.5, 1.9,
        0.095, 6.0, 6.3, 9.1, 2.8, 0.98, 2.4, 0.15,
        2.0, 0.074
    };

    int bestKey = 0;
    double bestScore = 1e100;

    for (int key = 0; key < 26; ++key) {
        array<double, 26> freq{};

        for (int i = 0; i < 26; ++i) {
            int j = (i - key + 26) % 26;
            freq[j] = 100.0 * count[i] / total;
        }

        double score = 0.0;
        for (int i = 0; i < 26; ++i) {
            double diff = freq[i] - english[i];
            score += diff * diff;
        }

        if (score < bestScore) {
            bestScore = score;
            bestKey = key;
        }
    }

    string decrypted = decryptText(text, bestKey);
    cout << "Найден ключ: " << bestKey << '\n';
    cout << decrypted;
    if (decrypted.empty() || decrypted.back() != '\n') cout << '\n';
}

int main(int argc, char** argv) {
    setlocale(LC_ALL, "Russian");
    if (argc < 2) {
        printUsage();
        return 1;
    }

    string command = argv[1];

    if (command == "encrypt" || command == "decrypt") {
        if (argc != 5) {
            printUsage();
            return 1;
        }
        long long key = 0;
        if (!parseKey(argv[2], key)) {
            cerr << "Ошибка: ключ должен быть целым числом.\n";
            return 1;
        }

        string text;
        if (!readFile(argv[3], text)) {
            cerr << "Ошибка: не удалось открыть входной файл: " << argv[3] << '\n';
            return 1;
        }

        string result = (command == "encrypt")
            ? encryptText(text, key)
            : decryptText(text, key);

        if (!writeFile(argv[4], result)) {
            cerr << "Ошибка: не удалось открыть выходной файл: " << argv[4] << '\n';
            return 1;
        }

        return 0;
    }

    if (command == "bruteforce") {
        if (argc != 3) {
            printUsage();
            return 1;
        }

        string text;
        if (!readFile(argv[2], text)) {
            cerr << "Ошибка: не удалось открыть файл: " << argv[2] << '\n';
            return 1;
        }

        bruteForce(text);
        return 0;
    }

    if (command == "crack") {
        if (argc != 3) {
            printUsage();
            return 1;
        }

        string text;
        if (!readFile(argv[2], text)) {
            cerr << "Ошибка: не удалось открыть файл: " << argv[2] << '\n';
            return 1;
        }

        crack(text);
        return 0;
    }

    printUsage();
    return 1;
}
