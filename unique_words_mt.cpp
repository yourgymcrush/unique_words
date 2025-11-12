#include <iostream>
#include <sstream>
#include <string>
#include <set>
#include <unordered_set>
#include <iterator>
#include <thread>
#include <fstream>
#include <string_view>
#include <algorithm>
#include <mutex>
#include <vector>

constexpr int numOfArgs = 2;
constexpr int minThreadsCount = 1;
constexpr int minTextPartSize = 10;

static int countAvaliableCPU();

class Reader {

public:
    Reader(const std::string& fileName) {
       inputFile.open(fileName);

        if (!inputFile.is_open()) {
            throw(std::invalid_argument("could not open file " + fileName));
        }
    }

    Reader(char* fileName) : Reader(std::string(fileName)) {}

    ~Reader() {
        if (inputFile.is_open()) {
            inputFile.close();
        }
    }

    size_t countUniqueWords() {
        readMultiThread(countAvaliableCPU());

        return unique_words.size();
    }

private:
    void readSingleThread() {
        if (!inputFile.is_open()) return;
        std::string word;

        while (!inputFile.eof()) {
            inputFile >> word;

            if (word.size()) {
                unique_words.insert(word);
            }
        }
    }

    void readMultiThread(int CPUCount = minThreadsCount) {
        if (!inputFile.is_open()) return;

        std::string fileText = readToStr();
        size_t textSize = fileText.length();
        size_t partSize = textSize / CPUCount >= minTextPartSize ? textSize / CPUCount : minTextPartSize;
        std::string_view str = fileText;

        std::vector<std::thread> threads;
        for (int i = 0; i < CPUCount; i++) {
            if (!str.size()) break;

            auto partEnd = str.begin() + partSize;
            auto space = partEnd < str.end()
                ? std::find_if(partEnd, str.end(), [](char c) {
                    return std::isspace(c);
                })
                : str.end();
        
            auto part = str.substr(0, space - str.begin());
            str.remove_prefix(space - str.begin());
            
            std::thread thr(&Reader::readPart, this, std::string(part));
            threads.push_back(std::move(thr));
        }

        for (auto& thr : threads) {
            thr.join();
        }
    }

    std::string readToStr() {
        if (!inputFile.is_open()) return {};
        
        inputFile.seekg(0, std::ios::end);
        size_t size = inputFile.tellg();
        std::string buffer(size, ' ');
        inputFile.seekg(0);
        inputFile.read(&buffer[0], size); 

        return buffer;
    }

    void readPart(const std::string& part) {
        std::stringstream ss(part);
        std::string word;

        while(!ss.eof()) {
            word = "";
            ss >> word;
            if (word.size()) {
                std::lock_guard<std::mutex> guard(m);
                unique_words.insert(word);
            }
        }
    }

private:
    std::fstream inputFile;
    std::unordered_set<std::string> unique_words;
    std::mutex m; 
};

static int countAvaliableCPU() {
    int CPUCount  = std::thread::hardware_concurrency();

    return CPUCount >= minThreadsCount ? CPUCount : minThreadsCount;
}

int main(int argc, char* argv[]) {
    try {
        if (argc != numOfArgs) {
            std::cout << "usage: ./{binary name} {file name}" << std::endl;
            return 1;
        }

        Reader fileReader(argv[1]);
        size_t count = fileReader.countUniqueWords();

        std::cout << count << std::endl; 
    } catch(const std::exception &ex) {
        std::cout << "ERROR: " << ex.what() << std::endl;
    }
}
