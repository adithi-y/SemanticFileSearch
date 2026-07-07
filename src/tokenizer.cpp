#include "include/tokenizer.hpp"
#include <cstdint>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iterator>

static bool parseJsonNumber(const std::string& json, const std::string& key, size_t& outValue) {
    auto pos = json.find(key);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos);
    if (pos == std::string::npos) return false;
    pos++;
    while (pos < json.size() && std::isspace((unsigned char)json[pos])) pos++;
    bool negative = false;
    if (pos < json.size() && json[pos] == '-') { negative = true; pos++; }
    if (pos >= json.size() || !std::isdigit((unsigned char)json[pos])) return false;
    size_t value = 0;
    while (pos < json.size() && std::isdigit((unsigned char)json[pos])) {
        value = value * 10 + static_cast<size_t>(json[pos] - '0');
        pos++;
    }
    outValue = negative ? static_cast<size_t>(-static_cast<int64_t>(value)) : value;
    return true;
}

bool Tokenizer::loadVocab(const std::string& vocabPath) {
    std::ifstream ifs(vocabPath);
    if (!ifs) return false;

    vocab.clear();
    std::string line;
    int64_t idx = 0;
    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        vocab[line] = idx;
        if (line == "[UNK]") unkId = idx;
        if (line == "[CLS]") clsId = idx;
        if (line == "[SEP]") sepId = idx;
        if (line == "[PAD]") padId = idx;
        idx++;
    }
    if (unkId < 0) unkId = 100;
    if (clsId < 0) clsId = 101;
    if (sepId < 0) sepId = 102;
    if (padId < 0) padId = 0;
    return true;
}

bool Tokenizer::loadConfig(const std::string& configPath) {
    std::ifstream ifs(configPath);
    if (!ifs) return false;
    std::string json((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    size_t configuredLength;
    if (parseJsonNumber(json, "\"max_length\"", configuredLength)) {
        maxLength = configuredLength;
    }
    size_t configuredPadId;
    if (parseJsonNumber(json, "\"pad_id\"", configuredPadId)) {
        padId = static_cast<int64_t>(configuredPadId);
    }
    return true;
}

bool Tokenizer::isLoaded() const {
    return !vocab.empty();
}

static std::vector<std::string> splitOnSpace(const std::string& text) {
    std::vector<std::string> tokens;
    std::string token;
    for (char c : text) {
        if (std::isspace((unsigned char)c)) {
            if (!token.empty()) { tokens.push_back(token); token.clear(); }
        } else {
            token.push_back(std::tolower((unsigned char)c));
        }
    }
    if (!token.empty()) tokens.push_back(token);
    return tokens;
}

std::string Tokenizer::normalizeToken(const std::string& token) const {
    std::string out;
    out.reserve(token.size());
    for (char c : token) {
        if (std::isalnum((unsigned char)c)) out.push_back(std::tolower((unsigned char)c));
        else out.push_back(c);
    }
    return out;
}

std::vector<int64_t> Tokenizer::encode(const std::string& text, size_t maxLength) const {
    if (maxLength == 0) maxLength = this->maxLength;
    std::vector<int64_t> ids;
    ids.reserve(maxLength);
    ids.push_back(clsId >= 0 ? clsId : 101);
    for (auto& token : splitOnSpace(text)) {
        std::string norm = normalizeToken(token);
        auto it = vocab.find(norm);
        if (it != vocab.end()) ids.push_back(it->second);
        else ids.push_back(unkId >= 0 ? unkId : 100);
        if (ids.size() >= maxLength - 1) break;
    }
    ids.push_back(sepId >= 0 ? sepId : 102);
    while (ids.size() < maxLength) ids.push_back(padId >= 0 ? padId : 0);
    return ids;
}

std::vector<int64_t> Tokenizer::encodeAttentionMask(size_t tokenCount, size_t maxLength) const {
    if (maxLength == 0) maxLength = this->maxLength;
    std::vector<int64_t> mask(maxLength, 0);
    for (size_t i = 0; i < tokenCount && i < maxLength; ++i) mask[i] = 1;
    return mask;
}
