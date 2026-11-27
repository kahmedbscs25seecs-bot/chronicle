// ============================================================================
//  ConsoleView.cpp  -  Implementation of the console screen.
// ============================================================================
#include "ConsoleView.h"
#include <iostream>
#include <sstream>
#include <limits>

namespace chronicle {

// ---- Output ----------------------------------------------------------------

void ConsoleView::showWelcome() const {
    std::cout << "\n";
    std::cout << "  ===========================================\n";
    std::cout << "   CHRONICLE  -  Git for your brain\n";
    std::cout << "   A versioned, linked note-taking system\n";
    std::cout << "  ===========================================\n";
}

void ConsoleView::showMenu() const {
    std::cout << "\n----------------- MENU -----------------\n";
    std::cout << "  1. Add / edit a note\n";
    std::cout << "  2. Delete a note\n";
    std::cout << "  3. List current notes\n";
    std::cout << "  4. Commit (snapshot current notes)\n";
    std::cout << "  5. Show history (walk the version DAG)\n";
    std::cout << "  0. Exit\n";
    std::cout << "----------------------------------------\n";
    std::cout << "Choose: ";
}

void ConsoleView::showMessage(const std::string& msg) const {
    std::cout << "  " << msg << "\n";
}

void ConsoleView::showError(const std::string& msg) const {
    std::cout << "  [!] " << msg << "\n";
}

void ConsoleView::showNotes(const std::map<std::string, std::string>& notes) const {
    if (notes.empty()) {
        std::cout << "  (no notes yet -- add one with option 1)\n";
        return;
    }
    std::cout << "\n  Current notes (" << notes.size() << "):\n";
    for (const auto& note : notes) {
        // Show a short one-line preview of the content so long notes don't
        // flood the screen.
        std::string preview = note.second;
        // Collapse newlines into spaces for the preview.
        for (char& ch : preview) {
            if (ch == '\n' || ch == '\r') ch = ' ';
        }
        if (preview.size() > 50) {
            preview = preview.substr(0, 50) + "...";
        }
        std::cout << "   - " << note.first << " : " << preview << "\n";
    }
}

void ConsoleView::showHistory(const std::vector<HistoryEntry>& history) const {
    if (history.empty()) {
        std::cout << "  (no commits yet -- snapshot your notes with option 4)\n";
        return;
    }
    std::cout << "\n  Version history (newest first):\n";
    for (const auto& entry : history) {
        // Short fingerprint (first 8 chars) is plenty for humans to read.
        std::string shortHash = entry.hash.substr(0, 8);
        std::cout << "   * " << shortHash
                  << "  [" << entry.commit.timestamp << "]  "
                  << entry.commit.message << "\n";
    }
}

// ---- Input -----------------------------------------------------------------

int ConsoleView::readMenuChoice() const {
    std::string line;
    if (!std::getline(std::cin, line)) {
        return 0; // treat end-of-input as "exit" so the program never hangs
    }
    // Parse an integer out of the typed line. If it isn't a number, return -1
    // so the Controller can show "invalid choice" instead of crashing.
    std::istringstream iss(line);
    int choice;
    if (iss >> choice) return choice;
    return -1;
}

std::string ConsoleView::prompt(const std::string& label) const {
    std::cout << label;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

std::string ConsoleView::promptMultiline(const std::string& label) const {
    std::cout << label << "\n";
    std::cout << "  (type your note; finish with a single '.' on its own line)\n";
    std::string content;
    std::string line;
    bool first = true;
    while (std::getline(std::cin, line)) {
        if (line == ".") break;          // sentinel: end of input
        if (!first) content += "\n";     // join lines with newlines
        content += line;
        first = false;
    }
    return content;
}

} // namespace chronicle
