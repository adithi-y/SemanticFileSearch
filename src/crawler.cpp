#include "include/crawler.hpp"
#include<filesystem>
#include<chrono>
#include<windows.h>
#include<thread>
#include<iostream>
#include <vector>

static std::string wstring_to_utf8(const std::wstring& wstr) {
    if (wstr.empty()) return {};
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

crawler::crawler(sharedqueue& queue) : eventqueue(queue) {}

crawler::~crawler() {
    stop();
}

void crawler::stop() {
    running = false;
    if (watcherThread.joinable()) {
        watcherThread.join();
    }
}

void crawler::initialscan(const std::wstring& rootpath) {
    //recursive iteration
    //for each file push an ADDED event to eventqueue
    namespace fs = std::filesystem;
    fs::path root(rootpath);
    for (auto& entry : fs::recursive_directory_iterator(root)) {
        if (fs::is_regular_file(entry.path())) {
            std::wstring wp = entry.path().wstring();
            FileEvent ev {
                wstring_to_utf8(wp),
                Action::ADDED,
                std::chrono::system_clock::now()
            };
            eventqueue.push(ev);
        }
    }
}

void crawler::startwatching(const std::wstring& rootPath) {
    running = true;
    watcherThread = std::thread([this, rootPath]() {
        HANDLE hDir = CreateFileW(
            rootPath.c_str(),
            FILE_LIST_DIRECTORY,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL,
            OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS,
            NULL);

        if (hDir == INVALID_HANDLE_VALUE) {
            std::wcerr << L"Failed to open directory: " << rootPath << std::endl;
            return;
        }

        char buffer[1024];
        DWORD bytesReturned;

        while (running) {
            if (ReadDirectoryChangesW(
                hDir,
                &buffer,
                sizeof(buffer),
                TRUE,
                FILE_NOTIFY_CHANGE_FILE_NAME |
                FILE_NOTIFY_CHANGE_LAST_WRITE,
                &bytesReturned,
                NULL,
                NULL)) {

                if (!running) break;  // Check before processing

                FILE_NOTIFY_INFORMATION* fni = (FILE_NOTIFY_INFORMATION*)buffer;
                Action action;
                switch (fni->Action) {
                    case FILE_ACTION_ADDED: action = Action::ADDED; break;
                    case FILE_ACTION_MODIFIED: action = Action::MODIFIED; break;
                    case FILE_ACTION_REMOVED: action = Action::DELETED; break;
                    default: continue;
                }

                std::wstring ws(fni->FileName, fni->FileNameLength / sizeof(WCHAR));
                std::string fileNameUtf8 = wstring_to_utf8(ws);
                std::string rootUtf8 = wstring_to_utf8(rootPath);

                FileEvent ev {
                    rootUtf8 + "\\" + fileNameUtf8,
                    action,
                    std::chrono::system_clock::now()
                };
                eventqueue.push(ev);
            }
        }
        CloseHandle(hDir);
    });
}
