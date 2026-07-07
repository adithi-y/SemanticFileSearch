#include "include/indexer.hpp"
#include "include/embeddings.hpp"
#include "include/hash.hpp"
#include <iostream>
#include <chrono>
#include <unordered_map>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <cmath>

static std::unordered_map<std::string, std::chrono::system_clock::time_point> debounceMap;
static const std::chrono::milliseconds debounceInterval(500);
static const int DEBOUNCE_MAX_ENTRIES = 10000;  // Prevent unbounded memory growth

indexer::indexer(sharedqueue& q, database& d, const std::string& modelPath, const std::string& vocabPath, const std::string& configPath)
    : eventqueue(q), db(d), modelPath(modelPath) {
    bool vocabLoaded = tokenizer.loadVocab(vocabPath);
    bool configLoaded = tokenizer.loadConfig(configPath);
    if (!vocabLoaded) {
        std::cerr << "Tokenizer vocab not loaded: " << vocabPath << "\n";
    }
    if (!configLoaded) {
        std::cerr << "Tokenizer config not loaded: " << configPath << "\n";
    }
    if (vocabLoaded && configLoaded) {
        embeddingsEnabled = true;
    }
    std::ifstream modelFile(modelPath, std::ios::binary);
    if (!modelFile) {
        std::cerr << "Model file not found: " << modelPath << "\n";
        embeddingsEnabled = false;
    }
}

void indexer::startprocessing() {
    while (true) {
        auto eventOpt = eventqueue.pop();  // Returns optional
        if (!eventOpt.has_value()) {
            break;  // Shutdown signal received
        }
        handleevent(eventOpt.value());
    }
}

void indexer::handleevent(FileEvent& e) {
    auto now = std::chrono::system_clock::now();
    auto it = debounceMap.find(e.filePath);
    if (it != debounceMap.end()) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - it->second);
        if (elapsed < debounceInterval) {
            return;
        }
    }
    debounceMap[e.filePath] = now;


    if (e.action == Action::ADDED || e.action == Action::MODIFIED) {
        std::string hash = sha256_from_file(e.filePath);
        if (hash.empty()) hash = "";
        FileInfo info{ e.filePath, hash };
        db.upsertFile(info);

        if (embeddingsEnabled) {
            std::ifstream ifs(e.filePath, std::ios::binary);
            if (ifs) {
                std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
                auto ids = tokenizer.encode(content);
                auto mask = tokenizer.encodeAttentionMask(ids.size());
                auto embedding = EmbeddingEngine::getInstance(modelPath).generateEmbedding(ids, mask);
                if (!embedding.empty()) {
                    db.upsertEmbedding(e.filePath, embedding);
                }
            }
        }

        // The previous inverted-index path-token logic was preserved here as comments.
        // It originally collected file path tokens and mapped them to matching files.
        // Example old logic:
        // std::string token;
        // for (size_t i = 0; i < path.size(); ++i) {
        //     char c = path[i];
        //     if (c == '/' || c == '\\') {
        //         if (!token.empty()) { invertedIndex.insert(token, e.filePath); token.clear(); }
        //     } else token.push_back(std::tolower(c));
        // }
        // if (!token.empty()) invertedIndex.insert(token, e.filePath);
        // New implementation uses a prefix trie for token->file path indexing.
        std::string path = e.filePath;
        std::string token;
        for (size_t i = 0; i < path.size(); ++i) {
            char c = path[i];
            if (c == '/' || c == '\\') {
                if (!token.empty()) { invertedIndex.insert(token, e.filePath); token.clear(); }
            } else token.push_back((char)std::tolower((unsigned char)c));
        }
        if (!token.empty()) invertedIndex.insert(token, e.filePath);
        // std::cout << "upserted " << e.filePath << "\n";
    } 
    else if (e.action == Action::DELETED) {
        db.removeFile(e.filePath);
        // remove from prefix trie
        std::string path = e.filePath;
        std::string token;
        for (size_t i = 0; i < path.size(); ++i) {
            char c = path[i];
            if (c == '/' || c == '\\') {
                if (!token.empty()) { invertedIndex.remove(token, e.filePath); token.clear(); }
            } else token.push_back((char)std::tolower((unsigned char)c));
        }
        if (!token.empty()) invertedIndex.remove(token, e.filePath);
        // std::cout << "removed " << e.filePath << "\n";
    }


    // Cleanup debounce map if it gets too large
    if (debounceMap.size() > DEBOUNCE_MAX_ENTRIES) {
        auto now_cleanup = std::chrono::system_clock::now();
        for (auto it = debounceMap.begin(); it != debounceMap.end(); ++it) {
            auto age = std::chrono::duration_cast<std::chrono::seconds>(now_cleanup - it->second);
            if (age.count() > 3600) {
                debounceMap.erase(it);
                break;
            }
        }
    }
}

static float cosineSimilarity(const std::vector<float>& a, const std::vector<float>& b) {
    if (a.size() != b.size() || a.empty()) return 0.0f;
    double dot = 0.0;
    double normA = 0.0;
    double normB = 0.0;
    for (size_t i = 0; i < a.size(); ++i) {
        dot += static_cast<double>(a[i]) * static_cast<double>(b[i]);
        normA += static_cast<double>(a[i]) * static_cast<double>(a[i]);
        normB += static_cast<double>(b[i]) * static_cast<double>(b[i]);
    }
    if (normA <= 0.0 || normB <= 0.0) return 0.0f;
    return static_cast<float>(dot / (std::sqrt(normA) * std::sqrt(normB)));
}

std::vector<std::pair<std::string, float>> indexer::semanticSearch(const std::string& query, size_t topK) {
    std::vector<std::pair<std::string, float>> results;
    if (!embeddingsEnabled) {
        std::cerr << "Semantic search disabled: tokenizer/config/model not available." << std::endl;
        return results;
    }

    auto ids = tokenizer.encode(query);
    auto mask = tokenizer.encodeAttentionMask(ids.size());
    auto queryEmbedding = EmbeddingEngine::getInstance(modelPath).generateEmbedding(ids, mask);
    if (queryEmbedding.empty()) {
        std::cerr << "Failed to generate query embedding." << std::endl;
        return results;
    }

    auto stored = db.fetchEmbeddings();
    for (auto& [path, emb] : stored) {
        float score = cosineSimilarity(queryEmbedding, emb);
        results.emplace_back(path, score);
    }

    std::sort(results.begin(), results.end(), [](auto& a, auto& b) {
        return a.second > b.second;
    });
    if (results.size() > topK) results.resize(topK);
    return results;
}
