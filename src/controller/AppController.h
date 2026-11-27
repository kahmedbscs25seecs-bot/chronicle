#pragma once
// ============================================================================
//  AppController.h  -  The CONTROLLER layer. The "traffic cop".
//
//  The Controller owns the main loop. Each turn it:
//     1. asks the VIEW for the user's choice,
//     2. tells the MODEL to do the work,
//     3. asks the VIEW to show the result.
//
//  It holds REFERENCES (not copies) to the Model and View, so everyone shares
//  the same objects. Crucially: the Controller contains the "what to do when
//  the user picks 4" glue -- but it does NOT contain hashing, DAG-walking, or
//  screen-formatting. Each of those lives in its proper layer.
// ============================================================================
#include "../model/Repository.h"
#include "../view/ConsoleView.h"

namespace chronicle {

class AppController {
public:
    // The Controller is handed the Model and View from outside (in main.cpp).
    // This is "dependency injection": main wires the pieces together, so the
    // Controller isn't hard-wired to any specific Repository or View instance.
    AppController(Repository& model, ConsoleView& view);

    // Run the interactive loop until the user chooses to exit.
    void run();

private:
    // One handler per menu action. Each is a tiny "read -> model -> view" story.
    void handleAddOrEdit();
    void handleDelete();
    void handleListNotes();
    void handleCommit();
    void handleHistory();

    Repository& model_;   // reference to THE model
    ConsoleView& view_;   // reference to THE view
};

} // namespace chronicle
