#include "include/crawler.hpp"
#include "include/indexer.hpp"
#include "include/sharedqueue.hpp"
#include "include/database.hpp"
#include <thread>
#include <iostream>
#include <filesystem>

int main() {
    // Use a test directory - change this to your desired path
    std::wstring testPath = L"C:\\temp\\files";  // Adjust as needed

    // Create test directory if it doesn't exist
    std::filesystem::path p(testPath);
    if (!std::filesystem::exists(p)) {
        std::filesystem::create_directories(p);
        std::wcout << L"Created test directory: " << testPath << std::endl;
    }

    sharedqueue eventQueue;
    database db("file_index.db");

    crawler fileCrawler(eventQueue);
    indexer fileIndexer(eventQueue, db, "model.onnx", "vocab.txt", "tokenizer.json");

    // Start indexer thread
    std::thread indexerThread([&]() {
        fileIndexer.startprocessing();
    });

    std::cout << "Performing initial crawl..." << std::endl;
    fileCrawler.initialscan(testPath);

    std::wcout << L"Watching for changes..." << std::endl;
    fileCrawler.startwatching(testPath);

    std::cout << "Enter semantic queries below. Type 'exit' to stop." << std::endl;
    std::string query;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, query)) break;
        if (query == "exit") break;
        if (query.empty()) continue;

        auto results = fileIndexer.semanticSearch(query, 5);
        if (results.empty()) {
            std::cout << "No semantic results available." << std::endl;
            continue;
        }

        std::cout << "Top semantic results:" << std::endl;
        for (auto& [path, score] : results) {
            std::cout << "  " << score << "  " << path << std::endl;
        }
    }

    // Graceful shutdown
    std::cout << "\nShutting down..." << std::endl;
    fileCrawler.stop();
    eventQueue.shutdown();
    indexerThread.join();

    std::cout << "Done." << std::endl;
    return 0;
}
