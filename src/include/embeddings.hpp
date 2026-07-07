#pragma once

#include <cstdint>
#include <string>
#include <vector>

#ifdef USE_ONNXRUNTIME
#include <mutex>
#include <onnxruntime_cxx_api.h>
#endif

class EmbeddingEngine {
public:
    static EmbeddingEngine& getInstance(const std::string& modelPath = "model.onnx");
    std::vector<float> generateEmbedding(const std::vector<int64_t>& input_ids,
                                         const std::vector<int64_t>& attention_mask);
    EmbeddingEngine(const EmbeddingEngine&) = delete;
    EmbeddingEngine& operator=(const EmbeddingEngine&) = delete;

private:
#ifdef USE_ONNXRUNTIME
    EmbeddingEngine(const std::string& modelPath);
    Ort::Env env;
    Ort::Session session{nullptr};
    Ort::MemoryInfo memoryInfo;
    std::mutex runMutex;
#else
    EmbeddingEngine() = default;
#endif
};
