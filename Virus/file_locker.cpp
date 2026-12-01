
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>

const std::string MANIFEST_FILE = "file_locker_manifest.txt";

// ---------- Crypto helpers ----------

std::vector<uint8_t> deriveKeystream(const std::string& password, size_t length) {
    std::vector<uint8_t> keystream;
    keystream.reserve(length);

    uint64_t state = 1469598103934665603ULL; // FNV offset basis
    for (unsigned char c : password) {
        state ^= c;
        state *= 1099511628211ULL; // FNV prime
    }

    for (size_t i = 0; i < length; ++i) {
        state ^= (state << 13);
        state ^= (state >> 7);
        state ^= (state << 17);
        uint8_t keyByte = static_cast<uint8_t>(state & 0xFF)
                         ^ static_cast<uint8_t>(password[i % password.size()]);
        keystream.push_back(keyByte);
    }
    return keystream;
}

bool readWholeFile(const std::string& path, std::vector<uint8_t>& data) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    in.seekg(0, std::ios::end);
    std::streamsize size = in.tellg();
    if (size < 0) return false;
    in.seekg(0, std::ios::beg);
    data.resize(static_cast<size_t>(size));
    if (size > 0 && !in.read(reinterpret_cast<char*>(data.data()), size)) return false;
    return true;
}

bool writeWholeFile(const std::string& path, const std::vector<uint8_t>& data) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    if (!data.empty()) out.write(reinterpret_cast<const char*>(data.data()), data.size());
    return true;
}

void xorInPlace(std::vector<uint8_t>& data, const std::vector<uint8_t>& keystream) {
    for (size_t i = 0; i < data.size(); ++i) data[i] ^= keystream[i];
}

bool confirm(const std::string& action, const std::string& filename) {
    std::cout << "About to " << action << ": \"" << filename << "\". Proceed? (y/n): ";
    std::string answer;
    std::getline(std::cin, answer);
    return !answer.empty() && (answer[0] == 'y' || answer[0] == 'Y');
}

// ---------- Manifest helpers (remembers what's locked) ----------

std::vector<std::string> loadManifest() {
    std::vector<std::string> locked;
    std::ifstream in(MANIFEST_FILE);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty()) locked.push_back(line);
    }
    return locked;
}

void saveManifest(const std::vector<std::string>& locked) {
    std::ofstream out(MANIFEST_FILE, std::ios::trunc);
    for (const auto& name : locked) out << name << "\n";
}

void addToManifest(std::vector<std::string>& locked, const std::string& name) {
    if (std::find(locked.begin(), locked.end(), name) == locked.end()) {
        locked.push_back(name);
        saveManifest(locked);
    }
}

void removeFromManifest(std::vector<std::string>& locked, const std::string& name) {
    locked.erase(std::remove(locked.begin(), locked.end(), name), locked.end());
    saveManifest(locked);
}

// ---------- Core actions ----------

void lockFile(const std::string& filename, const std::string& password,
              std::vector<std::string>& manifest) {
    std::vector<uint8_t> data;
    if (!readWholeFile(filename, data)) {
        std::cout << "  Could not read \"" << filename << "\" - skipping.\n";
        return;
    }
    if (!confirm("LOCK (encrypt)", filename)) {
        std::cout << "  Skipped \"" << filename << "\".\n";
        return;
    }

    auto keystream = deriveKeystream(password, data.size());
    xorInPlace(data, keystream);

    std::string outName = filename + ".locked";
    if (!writeWholeFile(outName, data)) {
        std::cout << "  Failed to write output for \"" << filename << "\".\n";
        return;
    }
    std::cout << "  Encrypted -> \"" << outName << "\" (original left untouched).\n";
    addToManifest(manifest, outName);
}

void unlockFile(const std::string& filename, const std::string& password,
                std::vector<std::string>& manifest) {
    std::vector<uint8_t> data;
    if (!readWholeFile(filename, data)) {
        std::cout << "  Could not read \"" << filename << "\" - skipping.\n";
        return;
    }
    if (!confirm("UNLOCK (decrypt)", filename)) {
        std::cout << "  Skipped \"" << filename << "\".\n";
        return;
    }

    auto keystream = deriveKeystream(password, data.size());
    xorInPlace(data, keystream);

    // Decrypt back to the name with ".locked" stripped, if present.
    std::string outName = filename;
    const std::string suffix = ".locked";
    if (outName.size() > suffix.size() &&
        outName.substr(outName.size() - suffix.size()) == suffix) {
        outName = outName.substr(0, outName.size() - suffix.size());
    } else {
        outName = filename + ".unlocked";
    }

    if (!writeWholeFile(outName, data)) {
        std::cout << "  Failed to write output for \"" << filename << "\".\n";
        return;
    }
    std::cout << "  Decrypted -> \"" << outName << "\".\n";
    std::cout << "  (If the output looks like garbage, the password was wrong.)\n";
    removeFromManifest(manifest, filename);
}

// ---------- Main ----------

int main() {
    std::cout << "=== Simple File Locker (explicit, confirmed, XOR-based) ===\n";
    std::cout << "This tool only touches files you name below. Nothing automatic.\n\n";

    auto manifest = loadManifest();
    if (!manifest.empty()) {
        std::cout << "You currently have " << manifest.size()
                  << " file(s) locked with this tool:\n";
        for (const auto& f : manifest) std::cout << "  - " << f << "\n";
        std::cout << "\n";
    } else {
        std::cout << "No files are currently locked with this tool.\n\n";
    }

    std::cout << "Choose an option:\n";
    std::cout << "  1) Lock files\n";
    std::cout << "  2) Unlock files\n";
    std::cout << "Enter 1 or 2: ";
    std::string choice;
    std::getline(std::cin, choice);
    bool lock = (choice == "1");
    bool unlock = (choice == "2");

    if (!lock && !unlock) {
        std::cout << "Invalid choice. Exiting.\n";
        return 1;
    }

    std::cout << "Enter password: ";
    std::string password;
    std::getline(std::cin, password);
    if (password.empty()) {
        std::cout << "Password cannot be empty. Exiting.\n";
        return 1;
    }

    std::vector<std::string> files;
    if (unlock && !manifest.empty()) {
        std::cout << "\nEnter file names to unlock (from the list above), one at a time.\n";
    } else {
        std::cout << "\nEnter file names one at a time.\n";
    }
    std::cout << "Type an empty line when done.\n";
    while (true) {
        std::cout << "File: ";
        std::string name;
        std::getline(std::cin, name);
        if (name.empty()) break;
        files.push_back(name);
    }

    if (files.empty()) {
        std::cout << "No files entered. Exiting.\n";
        return 0;
    }

    std::cout << "\nProcessing " << files.size() << " file(s):\n";
    for (const auto& f : files) {
        if (lock) lockFile(f, password, manifest);
        else unlockFile(f, password, manifest);
    }

    std::cout << "\nDone.\n";
    return 0;
}
