#pragma once
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

// Simple prefix trie mapping string tokens to lists of file paths.
class TrieNode {
public:
    std::unordered_map<char, std::unique_ptr<TrieNode>> children;
    std::vector<std::string> files; // files that match this prefix
};

class Trie {
public:
    Trie();
    void insert(const std::string& token, const std::string& path);
    void remove(const std::string& token, const std::string& path);
    std::vector<std::string> lookupPrefix(const std::string& prefix) const;
private:
    std::unique_ptr<TrieNode> root;
};
