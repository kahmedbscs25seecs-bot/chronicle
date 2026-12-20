//part 5c: the HTML commit graph, used by the menu and the window
#pragma once
#include <fstream>
#include "notebook.h"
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

void exportGraph(Notebook& nb, const string& path) {
    ofstream out(path);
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
}
