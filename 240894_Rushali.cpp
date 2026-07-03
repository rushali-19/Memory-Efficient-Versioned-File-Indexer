#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <chrono>

using namespace std;




// Tokenization Class

class Tokenizer {
public:
    static string cleanToken(string word) {
        string cleaned = "";
        for (char c : word) {
            if (isalnum(c)) cleaned += (char)tolower(c);
        }
        return cleaned;
    }
};



// Versioned Index Class
class VersionedIndex {
private:
    string versionName;
    map<string, int> wordCounts;

public:
    VersionedIndex(string name) : versionName(name) {}

    // Overload 1
    void addWord(string word) {
        string cleaned = Tokenizer::cleanToken(word);
        if (cleaned.empty()) return;
        wordCounts[cleaned]++;
    }

    // Overload 2
    void addWord(string word, int count) {
        string cleaned = Tokenizer::cleanToken(word);
        if (cleaned.empty()) return;
        wordCounts[cleaned] += count;
    }

    int getFrequency(string word) const {
        string cleaned = Tokenizer::cleanToken(word);
        auto it = wordCounts.find(cleaned);
        return (it != wordCounts.end()) ? it->second : 0;
    }

    const map<string, int>& getData() const { return wordCounts; }
    string getName() const { return versionName; }
};



// Buffered File Reader

class BufferedFileReader {
private:
    size_t bufferSizeBytes;

public:
    BufferedFileReader(size_t kb) {
        if (kb < 256 || kb > 1024) 
            throw invalid_argument("Buffer must be 256KB - 1024KB");
        bufferSizeBytes = kb * 1024;
    }

    void readFileAndIndex(const string& filePath, VersionedIndex& index) {
        ifstream file(filePath, ios::binary);
        if (!file.is_open()) throw runtime_error("Could not open: " + filePath);

        vector<char> buffer(bufferSizeBytes);
        string leftover = "";

        while (file.read(buffer.data(), bufferSizeBytes) || file.gcount() > 0) {
            size_t bytesRead = file.gcount();
            string currentChunk = leftover + string(buffer.data(), bytesRead);
            
            string word = "";
            size_t lastAlnumPos = 0;

            for (size_t i = 0; i < currentChunk.length(); ++i) {
                if (isalnum(currentChunk[i])) {
                    word += currentChunk[i];
                } else {
                    if (!word.empty()) {
                        index.addWord(word);
                        word = "";
                    }
                    lastAlnumPos = i;
                }
            }

            // The word at the very end of the buffer might be incomplete

            leftover = word; 
        }
        if (!leftover.empty()) index.addWord(leftover);
        file.close();
    }
};


// Query Polymorphism

class BaseQuery {
public:
    virtual void execute() = 0;
    virtual ~BaseQuery() {}
};

class WordQuery : public BaseQuery {
    const VersionedIndex& idx;
    string target;
public:
    WordQuery(const VersionedIndex& i, string t) : idx(i), target(t) {}
    void execute() override {
        cout << "Query: Word Frequency" << endl;
        cout << "Word '" << target << "' appears " << idx.getFrequency(target) << " times." << endl;
    }
};



// User-Defined Template

template <typename T>
T getAbsoluteDifference(T a, T b) {
    return (a > b) ? (a - b) : (b - a);
}



class DiffQuery : public BaseQuery {
    const VersionedIndex &v1, &v2;
    string target;
public:
    DiffQuery(const VersionedIndex& i1, const VersionedIndex& i2, string t) 
        : v1(i1), v2(i2), target(t) {}
    void execute() override {
        int f1 = v1.getFrequency(target);
        int f2 = v2.getFrequency(target);
        cout << "Query: Difference" << endl;
        cout << v1.getName() << ": " << f1 << " | " << v2.getName() << ": " << f2 << endl;
        cout << "Difference: " << getAbsoluteDifference(f1, f2) << endl;
    }
};


class TopKQuery : public BaseQuery {
    const VersionedIndex& idx;
    int k;
public:
    TopKQuery(const VersionedIndex& i, int _k) : idx(i), k(_k) {}
    void execute() override {

        // Copy map to a vector for sorting

        vector<pair<string, int>> vec(idx.getData().begin(), idx.getData().end());
        
        // Sort by frequency (second element) in descending order
        
        sort(vec.begin(), vec.end(), [](const pair<string, int>& a, const pair<string, int>& b) {
            return a.second > b.second;
        });

        cout << "Query: Top-" << k << " Words" << endl;
        for (int i = 0; i < k && i < vec.size(); ++i) {
            cout << i + 1 << ". " << vec[i].first << ": " << vec[i].second << endl;
        }
    }
};



// Main Execution 

int main(int argc, char* argv[]) {
    auto start = chrono::high_resolution_clock::now();

    try {
        
        map<string, string> args;
        for (int i = 1; i < argc; i++) {
            string key = argv[i];
            if (i + 1 < argc && key.substr(0, 2) == "--") {
                args[key] = argv[++i];
            }
        }

        int kb = stoi(args["--buffer"]);
        BufferedFileReader reader(kb);
        
        // Handle Version 1 (Dataset v1/ Dataset 1)
        VersionedIndex idx1(args["--version"] != "" ? args["--version"] : args["--version1"]);
        string file1 = args["--file"] != "" ? args["--file"] : args["--file1"];
        reader.readFileAndIndex(file1, idx1);

        



        // -- Start Of The Query Logic --
        BaseQuery* query = nullptr;

        if (args["--query"] == "word") {
            query = new WordQuery(idx1, args["--word"]);
        } 
        else if (args["--query"] == "top") {
            query = new TopKQuery(idx1, stoi(args["--top"]));
        }
        else if (args["--query"] == "diff") {
            // Loading the second dataset only if it's a diff query
            VersionedIndex idx2(args["--version2"]);
            reader.readFileAndIndex(args["--file2"], idx2);
            query = new DiffQuery(idx1, idx2, args["--word"]);
        }

        // Required Output: Printing the version name(s)
        if (args["--query"] == "diff") {
            cout << "Versions: " << args["--version1"] << " and " << args["--version2"] << endl;
        } else {
            cout << "Version: " << idx1.getName() << endl;
        }

        // Execute the chosen query and cleaning up the memory
        if (query) {
            query->execute();
            delete query;
        }
        // -- End Of Query Logic --




        // Required Outputs

        auto end = chrono::high_resolution_clock::now();
        chrono::duration<double> elapsed = end - start;
        
        cout << "----------------------------" << endl;
        cout << "Buffer Size: " << kb << " KB" << endl;
        cout << "Execution Time: " << fixed << setprecision(4) << elapsed.count() << " seconds" << endl;

    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }

    return 0;
}