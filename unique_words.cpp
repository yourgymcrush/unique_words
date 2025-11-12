#include <iostream>
#include <sstream>
#include <string>
#include <set>
#include <unordered_set>
#include <iterator>
#include <cassert>

static void test() ;
static int count(std::istream& input);

static void test() {
    std::stringstream ss;

    ss << "a horse and a dog";

    assert(count(ss) == 4);
}

static int count(std::istream& input) {
    std::string line;
    std::unordered_set<std::string> unique;

    while (input >> line) {
        unique.insert(line);
    }

    return unique.size();
}

int main() {
    test();

    std::cout << count(std::cin) << std::endl;
}