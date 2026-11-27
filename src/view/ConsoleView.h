#pragma once
// ============================================================================
//  ConsoleView.h  -  The VIEW layer. Everything the user SEES or TYPES.
//
//  Golden rule of the View: it knows how to PRINT things and READ raw input,
//  but it makes NO decisions. It never edits a note, never creates a commit.
//  It is a dumb, replaceable "screen". If tomorrow you wanted a graphical UI,
//  you'd swap out ONLY this file -- the Model and Controller wouldn't change.
//  That swappability is the whole reason MVC exists.
// ============================================================================
#include "../model/Repository.h"   // for HistoryEntry (a plain data bundle)
#include <string>
#include <vector>

namespace chronicle {

class ConsoleView {
public:
    // ---- Output -----------------------------------------------------------
    void showWelcome() const;
    void showMenu() const;
    void showMessage(const std::string& msg) const;          // neutral info
    void showError(const std::string& msg) const;            // problems

    // Show the current working notes (name -> content preview).
    void showNotes(const std::map<std::string, std::string>& notes) const;

    // Show the version history (newest first). We receive plain data from the
    // Model via the Controller and just format it -- no logic here.
    void showHistory(const std::vector<HistoryEntry>& history) const;

    // ---- Input ------------------------------------------------------------
    // Read one menu choice. Returns the integer the user typed (or -1 if junk).
    int readMenuChoice() const;

    // Prompt for a single line of text and return it.
    std::string prompt(const std::string& label) const;

    // Prompt for multi-line note content; user ends with a line containing ".".
    std::string promptMultiline(const std::string& label) const;
};

} // namespace chronicle
