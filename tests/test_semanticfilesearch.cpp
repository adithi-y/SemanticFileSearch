#include <cassert>
#include <fstream>
#include <filesystem>
#include <iostream>
#include "include/hash.hpp"
#include "include/tokenizer.hpp"

int main() {
    std::filesystem::path tempFile = std::filesystem::temp_directory_path() / "sfs_test.txt";
    std::ofstream ofs(tempFile);
    ofs << "hello world";
    ofs.close();

    std::string hash = sha256_from_file(tempFile.string());
    assert(!hash.empty());
    std::cout << "SHA256 OK: " << hash << std::endl;

    Tokenizer tokenizer;
    bool vocabLoaded = tokenizer.loadVocab("vocab.txt");
    bool configLoaded = tokenizer.loadConfig("tokenizer.json");
    assert(vocabLoaded);
    assert(configLoaded);

    auto ids = tokenizer.encode("test semantic query");
    assert(!ids.empty());
    auto mask = tokenizer.encodeAttentionMask(ids.size());
    assert(mask.size() >= ids.size());

    std::filesystem::remove(tempFile);
    std::cout << "Basic tests passed." << std::endl;
    return 0;
}
