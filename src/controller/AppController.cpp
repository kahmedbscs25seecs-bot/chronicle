// ============================================================================
//  AppController.cpp  -  Implementation of the main loop and menu handlers.
// ============================================================================
#include "AppController.h"

namespace chronicle {

AppController::AppController(Repository& model, ConsoleView& view)
    : model_(model), view_(view) {}

void AppController::run() {
    view_.showWelcome();

    // The classic menu loop: show menu, read choice, dispatch, repeat.
    bool running = true;
    while (running) {
        view_.showMenu();
        int choice = view_.readMenuChoice();

        switch (choice) {
            case 1: handleAddOrEdit(); break;
            case 2: handleDelete();    break;
            case 3: handleListNotes(); break;
            case 4: handleCommit();    break;
            case 5: handleHistory();   break;
            case 0:
                view_.showMessage("Goodbye. Your brain is safely versioned.");
                running = false;
                break;
            default:
                view_.showError("Invalid choice, please try again.");
                break;
        }
    }
}

// ---- Each handler is a small "read -> model -> view" story ------------------

void AppController::handleAddOrEdit() {
    // 1. READ from the view
    std::string name = view_.prompt("Note name: ");
    if (name.empty()) {
        view_.showError("Note name cannot be empty.");
        return;
    }
    std::string content = view_.promptMultiline("Enter note content:");

    // 2. Ask the MODEL to do the work
    model_.addOrEditNote(name, content);

    // 3. Ask the VIEW to report the result
    view_.showMessage("Saved note '" + name + "'.");
}

void AppController::handleDelete() {
    std::string name = view_.prompt("Name of note to delete: ");
    if (model_.deleteNote(name)) {
        view_.showMessage("Deleted note '" + name + "'.");
    } else {
        view_.showError("No note named '" + name + "'.");
    }
}

void AppController::handleListNotes() {
    // The controller just passes the model's data straight to the view.
    view_.showNotes(model_.workingNotes());
}

void AppController::handleCommit() {
    if (model_.workingNotes().empty()) {
        view_.showError("Nothing to commit -- add a note first.");
        return;
    }
    std::string message = view_.prompt("Commit message: ");
    if (message.empty()) message = "(no message)";

    std::string hash = model_.commit(message);
    view_.showMessage("Committed snapshot " + hash.substr(0, 8) + ".");
}

void AppController::handleHistory() {
    // Model produces the data (a DAG walk); View formats it. Perfect MVC split.
    view_.showHistory(model_.history());
}

} // namespace chronicle
