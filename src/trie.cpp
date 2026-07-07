#include "include/trie.hpp"
#include <algorithm>

Trie::Trie() : root(std::make_unique<TrieNode>()) {}

void Trie::insert(const std::string& token, const std::string& path) {
    TrieNode* node = root.get();
    for (char c : token) {
        if (!node->children.count(c)) node->children[c] = std::make_unique<TrieNode>();
        node = node->children[c].get();
        // add path if not already present
        if (std::find(node->files.begin(), node->files.end(), path) == node->files.end())
            node->files.push_back(path);
    }
}

void Trie::remove(const std::string& token, const std::string& path) {
    TrieNode* node = root.get();
    for (char c : token) {
        auto it = node->children.find(c);
        if (it == node->children.end()) return;
        node = it->second.get();
        auto &files = node->files;
        files.erase(std::remove(files.begin(), files.end(), path), files.end());
    }
}

std::vector<std::string> Trie::lookupPrefix(const std::string& prefix) const {
    const TrieNode* node = root.get();
    for (char c : prefix) {
        auto it = node->children.find(c);
        if (it == node->children.end()) return {};
        node = it->second.get();
    }
    return node->files;
}
