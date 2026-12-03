#include "../Header files/faculty.h"
#include "../Header files/menu.h"
#include "../Storage/fileStorageService.h"
#include "../Storage/logger.h"
#include "../Exceptions/exceptions.h"
#include <iostream>
#include <filesystem>
#include <format>
#include <string>
#include <system_error>

int main() {
    Faculty faculty("Faculty of Computer Systems and Networks");

    try {
        Logger::info("Application started.");
    } catch (const AppException& ex) {
        std::cerr << "[Startup Warning] " << ex.what() << "\n";
    }

    bool restored = false;
    const bool autosaveExists = std::filesystem::exists(FileStorageService::AUTOSAVE_FILE);
    if (autosaveExists) {
        try {
            FileStorageService::loadState(faculty, FileStorageService::AUTOSAVE_FILE);
            restored = true;
        } catch (const AppException& ex) {
            std::cerr << "[Startup Warning] " << ex.what() << "\n";
            // Keep a copy of the unreadable autosave: the first autosave of the new
            // session would otherwise overwrite whatever could still be recovered from it.
            const std::string backupPath = std::string(FileStorageService::AUTOSAVE_FILE) + ".corrupt";
            std::error_code ec;
            std::filesystem::copy_file(FileStorageService::AUTOSAVE_FILE, backupPath,
                                       std::filesystem::copy_options::overwrite_existing, ec);
            std::cerr << (ec ? "[Startup Warning] Could not preserve the unreadable autosave file.\n"
                             : std::format("[Startup Warning] Unreadable autosave preserved as \"{}\".\n", backupPath));
            try {
                Logger::error(std::format("Failed to restore autosave: {}", ex.what()));
            } catch (const AppException& logEx) {
                std::cerr << "[Startup Warning] " << logEx.what() << "\n";
            }
        }
    }

    try {
        if (restored) {
            Logger::info(std::format(R"(Restored previous session state from "{}".)",
                                     FileStorageService::AUTOSAVE_FILE));
            std::cout << std::format(R"(Previous session state automatically restored from "{}".)",
                                     FileStorageService::AUTOSAVE_FILE) << "\n";
        } else if (!autosaveExists) {
            Logger::info("No previous autosave found. Starting with an empty state.");
        }
    } catch (const AppException& ex) {
        std::cerr << "[Startup Warning] " << ex.what() << "\n";
    }

    runMainMenu(faculty);

    try {
        Logger::info("Application terminated normally.");
    } catch (const AppException& ex) {
        std::cerr << "[Shutdown Warning] " << ex.what() << "\n";
    }

    return 0;
}
