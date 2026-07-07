#pragma once
#include <string>
#include <functional>
#include <thread>
#include <atomic>
#include "sharedqueue.hpp"

class crawler {
public:
    crawler(sharedqueue& queue);
    ~crawler();
    void initialscan(const std::wstring& rootpath);
    void startwatching(const std::wstring& rootpath);
    void stop();

private:
    sharedqueue& eventqueue;
    std::thread watcherThread;
    std::atomic<bool> running{false};
};
