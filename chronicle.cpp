#include <iostream>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <string>
#include <map>
#include <unordered_map>
#include <vector>
#include <ctime>
#include <cstdint>
#include <cstring>
using namespace std;

// FNV-1a: turns any string into a short fingerprint. Same input -> same
// fingerprint, every time, so it can act as a commit's ID.
string hashContent(const string& data) {
    uint64_t hash = 1469598103934665603ULL;
    for (unsigned char byte : data) {
        hash ^= byte;
        hash *= 1099511628211ULL;
    }
    ostringstream oss;
    oss << hex << setw(16) << setfill('0') << hash;
    return oss.str();
}

// One saved snapshot of the notes, plus a link to the commit before it.
// That parent link is what turns the commits into a DAG.
struct Commit {
    string id;
    string parentId;              // "" means this is the first commit
    string message;
    string timestamp;
    map<string, string> notes;    // noteName -> content, at this point in time
};

class Notebook {
private:
    unordered_map<string, Commit> commits;   // ALL history, keyed by commit id
    map<string, string> working;             // notes being edited right now
    string head;                             // id of the latest commit ("" = none)

public:
    void addOrEditNote(const string& name, const string& content) {
        working[name] = content;
    }

    bool deleteNote(const string& name) {
        return working.erase(name) > 0;
    }

    void listNotes() const {
        if (working.empty()) {
            cout << "  (no notes yet)\n";
            return;
        }
        for (const auto& note : working) {
            string preview = note.second;
            for (char& ch : preview) if (ch == '\n') ch = ' ';
            if (preview.size() > 50) preview = preview.substr(0, 50) + "...";
            cout << "  - " << note.first << " : " << preview << "\n";
        }
    }

    string commit(const string& message) {
        Commit c;
        c.parentId = head;
        c.message = message;
        c.notes = working;

        time_t now = time(nullptr);
        char buf[64];
        tm* lt = localtime(&now);
        c.timestamp = (lt && strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", lt))
                          ? string(buf) : "unknown-time";

        // Fingerprint the commit from everything that makes it unique.
        ostringstream raw;
        raw << c.parentId << c.message << c.timestamp;
        for (const auto& note : c.notes) raw << note.first << note.second;
        c.id = hashContent(raw.str());

        commits[c.id] = c;
        head = c.id;
        return c.id;
    }

    // Newest-first list, walking the parent link back through the DAG.
    vector<Commit> history() const {
        vector<Commit> result;
        string current = head;
        while (!current.empty()) {
            auto it = commits.find(current);
            if (it == commits.end()) break;
            result.push_back(it->second);
            current = it->second.parentId;
        }
        return result;
    }

    bool hasCommits() const { return !head.empty(); }
    const map<string, string>& workingNotes() const { return working; }
};

// ---- Console printing -------------------------------------------------

void printHistory(const vector<Commit>& hist) {
    if (hist.empty()) {
        cout << "  (no commits yet)\n";
        return;
    }
    for (const auto& c : hist) {
        cout << "  * " << c.id.substr(0, 8)
             << "  [" << c.timestamp << "]  " << c.message << "\n";
    }
}

// A simple arrow chain in the terminal: newest commit on top, oldest at
// the bottom, same order the DAG's parent links walk through.
void printGraph(const vector<Commit>& hist) {
    if (hist.empty()) {
        cout << "  (no commits yet)\n";
        return;
    }
    for (size_t i = 0; i < hist.size(); i++) {
        cout << "  [" << hist[i].id.substr(0, 8) << "] \"" << hist[i].message
             << "\" (" << hist[i].timestamp << ")\n";
        if (i + 1 < hist.size()) cout << "      |\n";
    }
}

// Writes the same commit chain as a small HTML page: a styled card per
// commit, connected top to bottom. Open it in any browser.
void exportGraphHtml(const vector<Commit>& hist, const string& path) {
    ofstream out(path);
    out << "<!DOCTYPE html><html><head><meta charset='utf-8'>"
        << "<title>Chronicle - Commit Graph</title><style>"
        << "body{font-family:sans-serif;background:#1e1e2e;color:#eee;"
        << "display:flex;flex-direction:column;align-items:center;padding:40px;}"
        << ".card{background:#2a2a3d;border:2px solid #7aa2f7;border-radius:10px;"
        << "padding:14px 20px;margin:0;width:340px;box-shadow:0 2px 8px #0006;}"
        << ".hash{color:#7aa2f7;font-family:monospace;font-weight:bold;}"
        << ".msg{font-size:1.1em;margin:6px 0;}"
        << ".time{color:#999;font-size:0.85em;}"
        << ".line{width:2px;height:28px;background:#7aa2f7;}"
        << "</style></head><body><h2>Commit Graph (newest to oldest)</h2>";

    for (size_t i = 0; i < hist.size(); i++) {
        out << "<div class='card'>"
            << "<div class='hash'>" << hist[i].id.substr(0, 8) << "</div>"
            << "<div class='msg'>" << hist[i].message << "</div>"
            << "<div class='time'>" << hist[i].timestamp << "</div>"
            << "</div>";
        if (i + 1 < hist.size()) out << "<div class='line'></div>";
    }
    out << "</body></html>";
}

// ---- Menu loop ----------------------------------------------------------

int main() {
    Notebook notebook;

    cout << "\n  ===================================\n";
    cout << "   CHRONICLE - Git for your brain\n";
    cout << "  ===================================\n";

    bool running = true;
    while (running) {
        cout << "\n----------------- MENU -----------------\n";
        cout << "  1. Add / edit a note\n";
        cout << "  2. Delete a note\n";
        cout << "  3. List current notes\n";
        cout << "  4. Commit (snapshot current notes)\n";
        cout << "  5. Show history\n";
        cout << "  6. Show commit graph (console)\n";
        cout << "  7. Export commit graph (graph.html)\n";
        cout << "  0. Exit\n";
        cout << "------------------------------------------\n";
        cout << "Choose: ";

        string line;
        getline(cin, line);
        int choice;
        istringstream iss(line);
        if (!(iss >> choice)) choice = -1;

        switch (choice) {
            case 1: {
                cout << "Note name: ";
                string name;
                getline(cin, name);
                if (name.empty()) { cout << "  [!] Note name cannot be empty.\n"; break; }
                cout << "Enter note content (end with a single '.' on its own line):\n";
                string content, text;
                bool first = true;
                while (getline(cin, text) && text != ".") {
                    if (!first) content += "\n";
                    content += text;
                    first = false;
                }
                notebook.addOrEditNote(name, content);
                cout << "  Saved note '" << name << "'.\n";
                break;
            }
            case 2: {
                cout << "Name of note to delete: ";
                string name;
                getline(cin, name);
                if (notebook.deleteNote(name))
                    cout << "  Deleted note '" << name << "'.\n";
                else
                    cout << "  [!] No note named '" << name << "'.\n";
                break;
            }
            case 3:
                notebook.listNotes();
                break;
            case 4: {
                if (notebook.workingNotes().empty()) {
                    cout << "  [!] Nothing to commit -- add a note first.\n";
                    break;
                }
                cout << "Commit message: ";
                string message;
                getline(cin, message);
                if (message.empty()) message = "(no message)";
                string id = notebook.commit(message);
                cout << "  Committed snapshot " << id.substr(0, 8) << ".\n";
                break;
            }
            case 5:
                printHistory(notebook.history());
                break;
            case 6:
                printGraph(notebook.history());
                break;
            case 7:
                if (!notebook.hasCommits()) {
                    cout << "  [!] No commits yet -- nothing to export.\n";
                    break;
                }
                exportGraphHtml(notebook.history(), "graph.html");
                cout << "  Wrote graph.html -- open it in your browser.\n";
                break;
            case 0:
                cout << "  Goodbye. Your brain is safely versioned.\n";
                running = false;
                break;
            default:
                cout << "  [!] Invalid choice, please try again.\n";
                break;
        }
    }
    return 0;
}
