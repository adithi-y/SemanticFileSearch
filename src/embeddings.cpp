#include "include/embeddings.hpp"
#include <cstdint>

#ifdef USE_ONNXRUNTIME
#include <array>
#include <mutex>

EmbeddingEngine& EmbeddingEngine::getInstance(const std::string& modelPath) {
    static EmbeddingEngine instance(modelPath);
    return instance;
}

EmbeddingEngine::EmbeddingEngine(const std::string& modelPath)
    : env(ORT_LOGGING_LEVEL_WARNING, "EmbedEngine"),
      memoryInfo(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault)) {
    Ort::SessionOptions sessionOptions;
    sessionOptions.SetIntraOpNumThreads(1);
    sessionOptions.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    session = Ort::Session(env, modelPath.c_str(), sessionOptions);
}

std::vector<float> EmbeddingEngine::generateEmbedding(const std::vector<int64_t>& input_ids,
                                                      const std::vector<int64_t>& attention_mask) {
    std::lock_guard<std::mutex> lock(runMutex);

    std::array<int64_t, 2> inputShape{1, static_cast<int64_t>(input_ids.size())};
    Ort::Value inputTensor = Ort::Value::CreateTensor<int64_t>(
        memoryInfo, const_cast<int64_t*>(input_ids.data()), input_ids.size(), inputShape.data(), inputShape.size());
    Ort::Value maskTensor = Ort::Value::CreateTensor<int64_t>(
        memoryInfo, const_cast<int64_t*>(attention_mask.data()), attention_mask.size(), inputShape.data(), inputShape.size());

    const char* inputNames[] = {"input_ids", "attention_mask"};
    const char* outputNames[] = {"last_hidden_state"};

    auto output = session.Run(Ort::RunOptions{nullptr}, inputNames, {inputTensor, maskTensor}, 2, outputNames, 1);
    float* floatArray = output[0].GetTensorMutableData<float>();
    auto typeInfo = output[0].GetTensorTypeAndShapeInfo();
    auto shape = typeInfo.GetShape();
    if (shape.size() < 3) return {};
    size_t dim = static_cast<size_t>(shape[2]);
    return std::vector<float>(floatArray, floatArray + dim);
}
#else
EmbeddingEngine& EmbeddingEngine::getInstance(const std::string& modelPath) {
    static EmbeddingEngine instance;
    return instance;
}

std::vector<float> EmbeddingEngine::generateEmbedding(const std::vector<int64_t>&, const std::vector<int64_t>&) {
    return {};
}
#endif
