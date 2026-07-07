#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>

class Tokenizer {
public:
    Tokenizer() = default;
    bool loadVocab(const std::string& vocabPath);
    bool loadConfig(const std::string& configPath);
    bool isLoaded() const;
    std::vector<int64_t> encode(const std::string& text, size_t maxLength = 0) const;
    std::vector<int64_t> encodeAttentionMask(size_t tokenCount, size_t maxLength = 0) const;
private:
    std::unordered_map<std::string, int64_t> vocab;
    int64_t unkId = -1;
    int64_t clsId = -1;
    int64_t sepId = -1;
    int64_t padId = -1;
    size_t maxLength = 128;
    std::string normalizeToken(const std::string& token) const;
};
