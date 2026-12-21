//part 2b: saving the notebook to a text file and loading it back
#pragma once
#include <fstream>
#include "notebook.h"
using namespace std;

//text is written as length:text, so newlines inside a note are safe
static void writeText(ostream& out, const string& text) {
    out << text.size() << ':' << text << '\n';
}

static bool readText(istream& in, string& text) {
    size_t length;
    char colon;
    if (!(in >> length) || !in.get(colon) || colon != ':') return false;
    if (length > 100000000) return false;   //a damaged length could ask for gigabytes
    text.assign(length, ' ');
    if (length > 0 && !in.read(&text[0], length)) return false;
    return in.get() == '\n';
}

static void writeNotes(ostream& out, const NoteTree& notes) {
    out << notes.size() << '\n';
    notes.forEach([&](const string& name, const string& content) {
        writeText(out, name);
        writeText(out, content);
    });
}

static bool readNotes(istream& in, NoteTree& notes) {
    int count;
    if (!(in >> count) || count < 0) return false;
    for (int i = 0; i < count; i++) {
        string name, content;
        if (!readText(in, name) || !readText(in, content)) return false;
        notes.put(name, content);
    }
    return true;
}

bool saveNotebook(Notebook& nb, const string& path) {
    ofstream out(path, ios::binary);
    if (!out) return false;

    out << "chronicle 1\n";
    writeText(out, nb.branch);
    out << nb.counter << '\n';

    out << nb.branches.size() << '\n';
    nb.branches.forEach([&](const string& name, const string& id) {
        writeText(out, name);
        writeText(out, id);
    });

    out << nb.commits.size() << '\n';
    nb.commits.forEach([&](const string&, const Commit& c) {
        writeText(out, c.id);
        writeText(out, c.parent1);
        writeText(out, c.parent2);
        writeText(out, c.message);
        writeText(out, c.time);
        out << c.seq << '\n';
        writeNotes(out, c.notes);
    });

    writeNotes(out, nb.working);   //uncommitted edits are kept too
    return bool(out);
}

//0 loaded, 1 no file, 2 file is damaged
//call it on a new, empty notebook
int loadNotebook(Notebook& nb, const string& path) {
    ifstream in(path, ios::binary);
    if (!in) return 1;

    string header;
    getline(in, header);
    if (header != "chronicle 1") return 2;
    if (!readText(in, nb.branch) || !(in >> nb.counter)) return 2;

    int branchCount;
    if (!(in >> branchCount) || branchCount < 1) return 2;
    for (int i = 0; i < branchCount; i++) {
        string name, id;
        if (!readText(in, name) || !readText(in, id)) return 2;
        nb.branches.put(name, id);
    }

    int commitCount;
    if (!(in >> commitCount) || commitCount < 0) return 2;
    for (int i = 0; i < commitCount; i++) {
        Commit c;
        if (!readText(in, c.id) || !readText(in, c.parent1) || !readText(in, c.parent2)) return 2;
        if (!readText(in, c.message) || !readText(in, c.time)) return 2;
        if (!(in >> c.seq) || !readNotes(in, c.notes)) return 2;
        nb.commits.put(c.id, c);
    }

    NoteTree working;
    if (!readNotes(in, working)) return 2;

    //every link must point at a commit we actually have
    bool linksOk = nb.branches.contains(nb.branch);
    nb.commits.forEach([&](const string&, const Commit& c) {
        for (const string& p : {c.parent1, c.parent2})
            if (!p.empty() && !nb.commits.contains(p)) linksOk = false;
    });
    nb.branches.forEach([&](const string&, const string& id) {
        if (!id.empty() && !nb.commits.contains(id)) linksOk = false;
    });
    if (!linksOk) return 2;

    Commit* head = nb.commits.get(nb.head());
    nb.load(head ? head->notes : NoteTree());
    nb.working = working;
    return 0;
}
