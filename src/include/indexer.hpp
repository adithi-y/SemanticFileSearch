#pragma once
#include "sharedqueue.hpp"
#include "database.hpp"
#include "trie.hpp"
#include "tokenizer.hpp"
#include <unordered_map>
#include <vector>
#include <string>

class indexer {
public:
    indexer(sharedqueue& sq, database& db, const std::string& modelPath, const std::string& vocabPath, const std::string& configPath);
    void startprocessing();
    std::vector<std::pair<std::string, float>> semanticSearch(const std::string& query, size_t topK = 5);
private:
    sharedqueue& eventqueue;
    database& db;
    void handleevent(FileEvent& e);
    Trie invertedIndex;
    Tokenizer tokenizer;
    bool embeddingsEnabled = false;
    std::string modelPath;
};
