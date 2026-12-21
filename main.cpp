//part 5b: graph export and the menu
#include <iostream>
#include <fstream>
#include <cstdio>
#include "storage.h"
using namespace std;

string escapeHtml(const string& s) {
    string out;
    for (char c : s) {
        if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '&') out += "&amp;";
        else out += c;
    }
    return out;
}

bool exportGraph(Notebook& nb, const string& path) {
    ofstream out(path);
    if (!out) return false;
    out << "<!DOCTYPE html><html><head><meta charset='utf-8'><title>Chronicle graph</title>"
           "<style>body{font-family:sans-serif;background:#1e1e2e;color:#eee;padding:30px}"
           ".c{background:#2a2a3d;border-left:4px solid #7aa2f7;border-radius:8px;"
           "padding:10px 16px;margin:10px 0;max-width:520px}.m{border-color:#e0af68}"
           ".id{font-family:monospace;color:#7aa2f7}.b{background:#9ece6a;color:#000;"
           "border-radius:4px;padding:1px 6px;margin-left:6px;font-size:.8em}"
           ".t{color:#999;font-size:.85em}</style></head><body>"
           "<h2>Chronicle commit graph</h2>";

    nb.allCommits([&](const Commit& c) {
        out << "<div class='c" << (c.parent2.empty() ? "" : " m") << "'><span class='id'>" << c.id << "</span>";
        nb.forEachBranch([&](const string& name, const string& id) {
            if (id == c.id) out << "<span class='b'>" << escapeHtml(name) << "</span>";
        });
        out << "<div>" << escapeHtml(c.message) << "</div><div class='t'>" << c.time;
        if (!c.parent1.empty()) out << " &middot; parent " << c.parent1;
        if (!c.parent2.empty()) out << " + " << c.parent2;
        out << " &middot; " << c.notes.size() << " note(s)</div></div>";
    });
    out << "</body></html>";
    return bool(out);
}

//read a line and trim spaces at both ends
string ask(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) return "";
    size_t start = s.find_first_not_of(" \t\r");
    size_t end = s.find_last_not_of(" \t\r");
    return start == string::npos ? "" : s.substr(start, end - start + 1);
}

//-1 for anything that is not a small number
int askNumber(const string& prompt) {
    string s = ask(prompt);
    if (s.empty() || s.size() > 3) return -1;
    for (char c : s) if (c < '0' || c > '9') return -1;
    return stoi(s);
}

//a diff line that starts with -, + or ~ means something changed
bool hasChanges(const string& diffText) {
    bool lineStart = true;
    for (char c : diffText) {
        if (lineStart && (c == '-' || c == '+' || c == '~')) return true;
        lineStart = (c == '\n');
    }
    return false;
}

void printCommit(const Commit& c) {
    cout << "  * " << c.id << "  [" << c.time << "]  " << c.message;
    if (!c.parent2.empty()) cout << "   (merge of " << c.parent1 << " + " << c.parent2 << ")";
    cout << "\n";
}

const string SAVE_FILE = "chronicle.dat";

int main() {
    Notebook* book = new Notebook;
    int status = loadNotebook(*book, SAVE_FILE);
    if (status == 2) {
        //keep the damaged file aside and start fresh
        delete book;
        book = new Notebook;
        remove((SAVE_FILE + ".bad").c_str());   //windows will not rename over an old one
        rename(SAVE_FILE.c_str(), (SAVE_FILE + ".bad").c_str());
    }
    Notebook& nb = *book;
    cout << "\n  =====================================\n"
            "    CHRONICLE  -  Git for your brain\n"
            "  =====================================\n";
    if (status == 0) cout << "  Loaded your notes from " << SAVE_FILE << ".\n";
    if (status == 2) cout << "  [!] " << SAVE_FILE << " was damaged. It was renamed to " << SAVE_FILE << ".bad and you start empty.\n";

    while (true) {
        cout << "\n[branch: " << nb.currentBranch() << "]"
             << (nb.hasUncommittedChanges() ? "  (uncommitted changes)" : "") << "\n"
             << "  NOTES     1 Add/edit   2 Delete   3 Search   4 List all\n"
             << "  EDITS     5 Undo       6 Redo\n"
             << "  VERSIONS  7 Commit     8 History  9 Restore  10 Diff\n"
             << "  BRANCHES  11 New      12 Switch  13 Merge   14 List\n"
             << "  OTHER     15 Export graph.html   0 Exit\n";

        int choice = askNumber("Choose: ");
        if (!cin) {                         //input closed (Ctrl+Z / Ctrl+D)
            cout << "\n  Input closed. Goodbye.\n";
            break;
        }
        if (choice == 0) {
            cout << "  Goodbye.\n";
            break;
        }

        switch (choice) {
        case 1: {
            string name = ask("Note name: ");
            if (name.empty()) { cout << "  [!] Name cannot be empty.\n"; break; }

            cout << "Content (finish with a line containing only '.'):\n";
            string content, line;
            bool first = true;
            while (getline(cin, line) && line != ".") {
                content += (first ? "" : "\n") + line;
                first = false;
            }
            nb.saveNote(name, content);
            cout << "  Saved '" << name << "'.\n";
            break;
        }
        case 2: {
            string name = ask("Note to delete: ");
            cout << (nb.deleteNote(name) ? "  Deleted.\n" : "  [!] No note with that name.\n");
            break;
        }
        case 3: {
            const string* text = nb.findNote(ask("Note name: "));
            if (text) cout << "-----\n" << *text << "\n-----\n";
            else cout << "  [!] No note with that name.\n";
            break;
        }
        case 4:
            if (nb.notes().size() == 0) cout << "  (no notes)\n";
            nb.notes().forEach([](const string& name, const string& text) {
                string preview = text.substr(0, text.find('\n')).substr(0, 40);
                cout << "  - " << name << " : " << preview << "\n";
            });
            break;
        case 5:
            cout << (nb.undo() ? "  Undone.\n" : "  [!] Nothing to undo.\n");
            break;
        case 6:
            cout << (nb.redo() ? "  Redone.\n" : "  [!] Nothing to redo.\n");
            break;
        case 7: {
            if (!nb.hasUncommittedChanges()) {
                cout << "  [!] Nothing changed since the last commit.\n";
                break;
            }
            string id = nb.commit(ask("Commit message: "));
            cout << "  Committed " << id << ".\n";
            break;
        }
        case 8:
            if (nb.head().empty()) cout << "  (no commits yet)\n";
            nb.history(printCommit);
            break;
        case 9: {
            const char* msg[] = {"  Notes restored. Commit to keep them.\n", "  [!] No commit with that ID.\n",
                                 "  [!] You have unsaved edits. Commit or undo them first.\n"};
            cout << msg[nb.restore(ask("Commit ID to restore: "))];
            break;
        }
        case 10: {
            string name = ask("Note name: ");
            string older = ask("Older commit ID: ");
            string newer = ask("Newer commit ID (blank = current notes): ");
            string out;
            const char* msg[] = {"", "  [!] No commit with the older ID.\n", "  [!] No commit with the newer ID.\n",
                                 "  [!] That note is in neither version.\n"};
            int r = nb.diff(name, older, newer, out);
            cout << (r == 0 ? out : msg[r]);
            if (r == 0 && !hasChanges(out)) cout << "  (no changes)\n";
            break;
        }
        case 11: {
            const char* msg[] = {"  Branch created.\n", "  [!] Name must be one word.\n",
                                 "  [!] That branch already exists.\n", "  [!] Commit something first.\n"};
            cout << msg[nb.createBranch(ask("New branch name: "))];
            break;
        }
        case 12: {
            const char* msg[] = {"  Switched.\n", "  [!] No such branch.\n",
                                 "  [!] Commit or undo your changes first.\n"};
            cout << msg[nb.switchBranch(ask("Switch to branch: "))];
            break;
        }
        case 13: {
            string id;
            int clashes = nb.merge(ask("Merge which branch into this one? "), id);
            if (clashes < 0) cout << "  [!] Cannot merge. Check the name, commit first, or it is already merged.\n";
            else cout << "  Merged as " << id << " (" << clashes << " note(s) changed on both sides, theirs kept).\n";
            break;
        }
        case 14:
            nb.forEachBranch([&](const string& name, const string& id) {
                cout << (name == nb.currentBranch() ? "  * " : "    ") << name
                     << "  -> " << (id.empty() ? "(no commits)" : id) << "\n";
            });
            break;
        case 15:
            if (exportGraph(nb, "graph.html")) cout << "  Wrote graph.html. Open it in a browser.\n";
            else cout << "  [!] Could not write graph.html.\n";
            break;
        default:
            cout << "  [!] Please type a number from the menu.\n";
        }
        saveNotebook(nb, SAVE_FILE);   //save after every step so closing the window loses nothing
    }

    if (saveNotebook(nb, SAVE_FILE)) cout << "  Saved to " << SAVE_FILE << ".\n";
    else cout << "  [!] Could not write " << SAVE_FILE << ".\n";
    delete book;
    return 0;
}
