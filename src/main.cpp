// ============================================================================
//  main.cpp  -  The entry point. Its ONLY job is to build the three MVC pieces
//               and hand them to each other, then start the loop.
//
//  Notice how small this file is. In a well-structured MVC program, main() is
//  almost boring -- it's just the "assembly line" that snaps the parts
//  together. All the interesting behavior lives in Model / View / Controller.
// ============================================================================
#include "model/Repository.h"
#include "view/ConsoleView.h"
#include "controller/AppController.h"

int main() {
    using namespace chronicle;

    Repository   model;                 // MODEL: the data + rules (hash map, DAG)
    ConsoleView  view;                  // VIEW: the screen
    AppController controller(model, view); // CONTROLLER: wires input->model->view

    controller.run();                   // start the interactive loop
    return 0;
}
