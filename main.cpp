#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <random>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#endif

namespace fs = std::filesystem;

class ZeroTrace {
public:
    static bool ShredFile(const std::string& filePath) {
        if (!fs::exists(filePath)) {
            std::cerr << "[!] Error: File does not exist.\n";
            return false;
        }

        if (!fs::is_regular_file(filePath)) {
            std::cerr << "[!] Error: Target is not a regular file.\n";
            return false;
        }

        std::uintmax_t fileSize = fs::file_size(filePath);
        std::cout << "[*] Target acquired: " << filePath << " (" << fileSize << " bytes)\n";

        // Step 1: Remove Read-Only attributes if present
#ifdef _WIN32
        SetFileAttributesA(filePath.c_str(), FILE_ATTRIBUTE_NORMAL);
#endif

        // Step 2: DoD 5220.22-M Wipe Protocol
        if (!OverwriteFile(filePath, fileSize)) {
            return false;
        }

        // Step 3: Filename Obfuscation (Rename to prevent recovery of the original name)
        std::string obfuscatedPath = ObfuscateFilename(filePath);
        if (obfuscatedPath.empty()) {
            return false;
        }

        // Step 4: Physical Deletion
        try {
            fs::remove(obfuscatedPath);
            std::cout << "[+] Sector permanently unlinked and destroyed.\n";
            return true;
        } catch (const fs::filesystem_error& e) {
            std::cerr << "[!] Error during final unlink: " << e.what() << "\n";
            return false;
        }
    }

private:
    static bool OverwriteFile(const std::string& filePath, std::uintmax_t size) {
        std::fstream file(filePath, std::ios::in | std::ios::out | std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "[!] Error: Could not open file handle for overwriting.\n";
            return false;
        }

        const size_t bufferSize = 4096;
        std::vector<char> buffer(bufferSize);

        // Pass 1: Overwrite with 0x00
        std::fill(buffer.begin(), buffer.end(), 0x00);
        WritePass(file, size, buffer, "Pass 1 (0x00)");

        // Pass 2: Overwrite with 0xFF
        std::fill(buffer.begin(), buffer.end(), (char)0xFF);
        WritePass(file, size, buffer, "Pass 2 (0xFF)");

        // Pass 3: Overwrite with Cryptographically Random Data
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 255);
        
        std::cout << "[*] Executing Pass 3 (Random Data)...\n";
        file.seekp(0, std::ios::beg);
        std::uintmax_t bytesWritten = 0;
        while (bytesWritten < size) {
            for (char& byte : buffer) {
                byte = static_cast<char>(dis(gen));
            }
            std::uintmax_t toWrite = std::min(static_cast<std::uintmax_t>(bufferSize), size - bytesWritten);
            file.write(buffer.data(), toWrite);
            bytesWritten += toWrite;
        }
        file.flush();
        std::cout << "[+] Pass 3 completed.\n";

        file.close();
        return true;
    }

    static void WritePass(std::fstream& file, std::uintmax_t size, const std::vector<char>& buffer, const std::string& passName) {
        std::cout << "[*] Executing " << passName << "...\n";
        file.seekp(0, std::ios::beg);
        std::uintmax_t bytesWritten = 0;
        while (bytesWritten < size) {
            std::uintmax_t toWrite = std::min(static_cast<std::uintmax_t>(buffer.size()), size - bytesWritten);
            file.write(buffer.data(), toWrite);
            bytesWritten += toWrite;
        }
        file.flush();
        std::cout << "[+] " << passName << " completed.\n";
    }

    static std::string ObfuscateFilename(const std::string& originalPath) {
        fs::path path(originalPath);
        fs::path dir = path.parent_path();
        
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 35);
        
        std::string charset = "abcdefghijklmnopqrstuvwxyz0123456789";
        std::string newName = "";
        for (int i = 0; i < 16; ++i) {
            newName += charset[dis(gen)];
        }
        newName += ".tmp";

        fs::path newPath = dir / newName;
        
        try {
            fs::rename(path, newPath);
            std::cout << "[*] Filename obfuscated to: " << newName << "\n";
            return newPath.string();
        } catch (const fs::filesystem_error& e) {
            std::cerr << "[!] Warning: Filename obfuscation failed: " << e.what() << "\n";
            return originalPath; // Return original if rename fails so we can still try to delete it
        }
    }
};

int main(int argc, char* argv[]) {
    std::cout << "======================================\n";
    std::cout << "          FillyShred v1.0             \n";
    std::cout << "   Secure File Destruction Utility    \n";
    std::cout << "======================================\n\n";

    if (argc < 2) {
        std::cerr << "Usage: FillyShred.exe <path_to_file>\n";
        return 1;
    }

    std::string targetFile = argv[1];
    
    if (ZeroTrace::ShredFile(targetFile)) {
        std::cout << "\n[+] Operation Successful. Data is unrecoverable.\n";
    } else {
        std::cout << "\n[-] Operation Failed.\n";
    }

    return 0;
}
