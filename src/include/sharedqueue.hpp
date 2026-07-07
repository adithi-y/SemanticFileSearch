#pragma once
#include <string>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <optional>

enum class Action { ADDED, MODIFIED, DELETED };

// metadata for any event
struct FileEvent {
    std::string filePath;
    Action action;
    std::chrono::system_clock::time_point timestamp;
};

class sharedqueue {
public:
    // producer(crawler) calls push
    void push(FileEvent event) {
        std::lock_guard<std::mutex> lock(mtx);
        queue.push(event);
        cv.notify_one();
    }
    
    // consumer(indexer) calls pop - returns empty optional if shutdown
    std::optional<FileEvent> pop() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this] { return !queue.empty() || shutdownFlag; });
        
        if (shutdownFlag && queue.empty()) {
            return std::nullopt;  // signal shutdown
        }
        
        FileEvent event = queue.front();
        queue.pop();
        return event;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mtx);
        return queue.empty();
    }
    
    void shutdown() {
        std::lock_guard<std::mutex> lock(mtx);
        shutdownFlag = true;
        cv.notify_all();
    }

private:
    std::queue<FileEvent> queue;
    mutable std::mutex mtx;
    std::condition_variable cv;
    bool shutdownFlag = false;
};
