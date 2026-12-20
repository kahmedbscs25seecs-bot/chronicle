//part 6: a simple window for the notebook (Windows only)
//it uses the same Notebook as the menu, only the screen is different
#include <windows.h>
#include <cstdio>
#include "storage.h"
using namespace std;

const string SAVE_FILE = "chronicle.dat";

enum {
    ID_BRANCH = 100, ID_BRANCH_NAME, ID_NEW_BRANCH, ID_MERGE_FROM, ID_MERGE,
    ID_SEARCH, ID_NOTE_LIST, ID_NAME, ID_CONTENT,
    ID_NEW, ID_SAVE, ID_DELETE, ID_UNDO, ID_REDO,
    ID_MESSAGE, ID_COMMIT, ID_HISTORY, ID_RESTORE, ID_DIFF, ID_STATUS
};

Notebook* book;
HWND window;
HFONT font;

HWND control(int id) { return GetDlgItem(window, id); }

void add(const char* type, const char* text, DWORD style, int x, int y, int width, int height, int id, DWORD exStyle = 0) {
    HWND h = CreateWindowExA(exStyle, type, text, WS_CHILD | WS_VISIBLE | style,
                             x, y, width, height, window, (HMENU)(INT_PTR)id, GetModuleHandle(nullptr), nullptr);
    SendMessage(h, WM_SETFONT, (WPARAM)font, TRUE);
}

void addButton(const char* text, int x, int y, int width, int id) {
    add("BUTTON", text, WS_TABSTOP | BS_PUSHBUTTON, x, y, width, 28, id);
}

void addEdit(int x, int y, int width, int height, int id, DWORD style = 0) {
    add("EDIT", "", WS_TABSTOP | ES_AUTOHSCROLL | style, x, y, width, height, id, WS_EX_CLIENTEDGE);
}

void addLabel(const char* text, int x, int y, int width) {
    add("STATIC", text, 0, x, y, width, 20, -1);
}

//text of a box, with the \r that windows adds taken out
string getText(int id) {
    HWND h = control(id);
    int length = GetWindowTextLengthA(h);
    string s(length + 1, '\0');
    GetWindowTextA(h, &s[0], length + 1);
    s.resize(length);

    string out;
    for (char c : s) if (c != '\r') out += c;
    return out;
}

//windows edit boxes need \r\n for a new line
void setText(int id, const string& text) {
    string out;
    for (char c : text) {
        if (c == '\n') out += '\r';
        out += c;
    }
    SetWindowTextA(control(id), out.c_str());
}

string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\n");
    size_t end = s.find_last_not_of(" \t\n");
    return start == string::npos ? "" : s.substr(start, end - start + 1);
}

string lower(string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return s;
}

void setStatus(const string& text) { SetWindowTextA(control(ID_STATUS), text.c_str()); }

//text of the picked row in a list box, "" if none
string selectedRow(int id) {
    HWND h = control(id);
    int row = (int)SendMessage(h, LB_GETCURSEL, 0, 0);
    if (row == LB_ERR) return "";
    int length = (int)SendMessage(h, LB_GETTEXTLEN, row, 0);
    string s(length + 1, '\0');
    SendMessage(h, LB_GETTEXT, row, (LPARAM)&s[0]);
    s.resize(length);
    return s;
}

string selectedComboText(int id) {
    HWND h = control(id);
    int row = (int)SendMessage(h, CB_GETCURSEL, 0, 0);
    if (row == CB_ERR) return "";
    int length = (int)SendMessage(h, CB_GETLBTEXTLEN, row, 0);
    string s(length + 1, '\0');
    SendMessage(h, CB_GETLBTEXT, row, (LPARAM)&s[0]);
    s.resize(length);
    return s;
}

//note list, filtered by the search box (name or text)
void showNoteList() {
    HWND list = control(ID_NOTE_LIST);
    SendMessage(list, LB_RESETCONTENT, 0, 0);
    string search = lower(trim(getText(ID_SEARCH)));
    book->notes().forEach([&](const string& name, const string& text) {
        if (search.empty() || lower(name).find(search) != string::npos || lower(text).find(search) != string::npos)
            SendMessageA(list, LB_ADDSTRING, 0, (LPARAM)name.c_str());
    });
}

//put a note in the boxes, or clear them if it is gone
void showNote(const string& name) {
    const string* text = book->findNote(name);
    setText(ID_NAME, text ? name : "");
    setText(ID_CONTENT, text ? *text : "");
    HWND list = control(ID_NOTE_LIST);
    int row = (int)SendMessageA(list, LB_FINDSTRINGEXACT, -1, (LPARAM)name.c_str());
    SendMessage(list, LB_SETCURSEL, text ? row : -1, 0);
}

//redraw everything from the notebook and save it to disk
void refresh() {
    Notebook& nb = *book;
    HWND branchBox = control(ID_BRANCH);
    HWND mergeBox = control(ID_MERGE_FROM);
    SendMessage(branchBox, CB_RESETCONTENT, 0, 0);
    SendMessage(mergeBox, CB_RESETCONTENT, 0, 0);
    nb.forEachBranch([&](const string& name, const string&) {
        SendMessageA(branchBox, CB_ADDSTRING, 0, (LPARAM)name.c_str());
        if (name != nb.currentBranch()) SendMessageA(mergeBox, CB_ADDSTRING, 0, (LPARAM)name.c_str());
    });
    int row = (int)SendMessageA(branchBox, CB_FINDSTRINGEXACT, -1, (LPARAM)nb.currentBranch().c_str());
    SendMessage(branchBox, CB_SETCURSEL, row, 0);

    showNoteList();

    HWND history = control(ID_HISTORY);
    SendMessage(history, LB_RESETCONTENT, 0, 0);
    nb.history([&](const Commit& c) {
        string row = c.id + "   " + c.time.substr(0, 16) + "   " + c.message;
        if (!c.parent2.empty()) row += "  (merge)";
        SendMessageA(history, LB_ADDSTRING, 0, (LPARAM)row.c_str());
    });

    string title = "Chronicle  -  branch " + nb.currentBranch();
    if (nb.hasUncommittedChanges()) title += "  (uncommitted changes)";
    SetWindowTextA(window, title.c_str());

    if (!saveNotebook(nb, SAVE_FILE)) setStatus("Could not write " + SAVE_FILE + ".");
}

//history rows start with the 8 character commit id
string selectedCommitId() { return selectedRow(ID_HISTORY).substr(0, 8); }

void onButton(int id) {
    Notebook& nb = *book;
    string name = trim(getText(ID_NAME));

    switch (id) {
    case ID_NEW:
        showNote("");
        SetFocus(control(ID_NAME));
        setStatus("Type a name and some text, then press Save.");
        break;
    case ID_SAVE:
        if (name.empty()) { setStatus("The note needs a name."); break; }
        nb.saveNote(name, getText(ID_CONTENT));
        refresh();
        showNote(name);
        setStatus("Saved '" + name + "'.");
        break;
    case ID_DELETE:
        if (!nb.deleteNote(name)) { setStatus("No note called '" + name + "'."); break; }
        refresh();
        showNote("");
        setStatus("Deleted '" + name + "'.");
        break;
    case ID_UNDO:
    case ID_REDO: {
        bool done = (id == ID_UNDO) ? nb.undo() : nb.redo();
        refresh();
        showNote(name);
        if (id == ID_UNDO) setStatus(done ? "Undone." : "Nothing to undo.");
        else setStatus(done ? "Redone." : "Nothing to redo.");
        break;
    }
    case ID_COMMIT: {
        if (!nb.hasUncommittedChanges()) { setStatus("Nothing changed since the last commit."); break; }
        string newId = nb.commit(trim(getText(ID_MESSAGE)));
        setText(ID_MESSAGE, "");
        refresh();
        setStatus("Committed " + newId + ".");
        break;
    }
    case ID_RESTORE: {
        const char* msg[] = {"Notes restored. Commit to keep them.", "Pick a commit in the history first.",
                             "You have unsaved edits. Commit or undo them first."};
        int result = nb.restore(selectedCommitId());
        refresh();
        showNote(name);
        setStatus(msg[result]);
        break;
    }
    case ID_DIFF: {
        string out;
        string commitId = selectedCommitId();
        const char* msg[] = {"", "Pick a commit in the history first.", "", "That note is in neither version."};
        int result = nb.diff(name, commitId, "", out);
        if (result != 0) { setStatus(msg[result]); break; }
        string title = "Changes to '" + name + "' since " + commitId;
        MessageBoxA(window, (out + "\n(- removed, + added)").c_str(), title.c_str(), MB_OK);
        break;
    }
    case ID_NEW_BRANCH: {
        const char* msg[] = {"Branch created. Pick it in the Branch list to switch to it.",
                             "Branch name must be one word.", "That branch already exists.", "Commit something first."};
        int result = nb.createBranch(trim(getText(ID_BRANCH_NAME)));
        if (result == 0) setText(ID_BRANCH_NAME, "");
        refresh();
        setStatus(msg[result]);
        break;
    }
    case ID_MERGE: {
        string other = selectedComboText(ID_MERGE_FROM);
        if (other.empty()) { setStatus("Pick a branch to merge from."); break; }
        string newId;
        int clashes = nb.merge(other, newId);
        refresh();
        showNote(name);
        if (clashes < 0) setStatus("Cannot merge. Commit first, or it is already merged.");
        else setStatus("Merged as " + newId + " (" + to_string(clashes) + " note(s) changed on both sides, theirs kept).");
        break;
    }
    }
}

void onBranchPicked() {
    string picked = selectedComboText(ID_BRANCH);
    if (picked.empty() || picked == book->currentBranch()) return;
    const char* msg[] = {"Switched to ", "No such branch: ", "Commit or undo your changes before switching to "};
    int result = book->switchBranch(picked);
    refresh();
    showNote("");
    setStatus(msg[result] + picked + ".");
}

void buildWindow() {
    addLabel("Branch:", 12, 16, 50);
    add("COMBOBOX", "", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 62, 12, 140, 200, ID_BRANCH);
    addEdit(222, 12, 120, 26, ID_BRANCH_NAME);
    addButton("New branch", 347, 11, 95, ID_NEW_BRANCH);
    addLabel("Merge from:", 470, 16, 80);
    add("COMBOBOX", "", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 552, 12, 140, 200, ID_MERGE_FROM);
    addButton("Merge", 697, 11, 80, ID_MERGE);

    addLabel("Search notes:", 12, 52, 200);
    addEdit(12, 72, 200, 26, ID_SEARCH);
    add("LISTBOX", "", WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, 12, 104, 200, 440, ID_NOTE_LIST, WS_EX_CLIENTEDGE);

    addLabel("Note name:", 227, 52, 200);
    addEdit(227, 72, 400, 26, ID_NAME);
    addEdit(227, 104, 400, 406, ID_CONTENT, ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL);
    addButton("New", 227, 516, 76, ID_NEW);
    addButton("Save", 308, 516, 76, ID_SAVE);
    addButton("Delete", 389, 516, 76, ID_DELETE);
    addButton("Undo", 470, 516, 76, ID_UNDO);
    addButton("Redo", 551, 516, 76, ID_REDO);

    addLabel("Commit message:", 642, 52, 200);
    addEdit(642, 72, 180, 26, ID_MESSAGE);
    addButton("Commit", 827, 71, 80, ID_COMMIT);
    addLabel("History of this branch (newest first):", 642, 106, 265);
    add("LISTBOX", "", WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, 642, 126, 265, 384, ID_HISTORY, WS_EX_CLIENTEDGE);
    SendMessage(control(ID_HISTORY), LB_SETHORIZONTALEXTENT, 600, 0);
    addButton("Restore", 642, 516, 100, ID_RESTORE);
    addButton("Diff note with now", 747, 516, 160, ID_DIFF);

    add("STATIC", "", SS_SUNKEN, 12, 556, 895, 22, ID_STATUS);
}

LRESULT CALLBACK onMessage(HWND h, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        window = h;
        buildWindow();
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int event = HIWORD(wParam);
        if (id == ID_NOTE_LIST && event == LBN_SELCHANGE) showNote(selectedRow(ID_NOTE_LIST));
        else if (id == ID_SEARCH && event == EN_CHANGE) showNoteList();
        else if (id == ID_BRANCH && event == CBN_SELCHANGE) onBranchPicked();
        else if (event == BN_CLICKED) onButton(id);
        return 0;
    }
    case WM_DESTROY:
        saveNotebook(*book, SAVE_FILE);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(h, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    book = new Notebook;
    int status = loadNotebook(*book, SAVE_FILE);
    if (status == 2) {
        //keep the damaged file aside and start fresh
        delete book;
        book = new Notebook;
        rename(SAVE_FILE.c_str(), (SAVE_FILE + ".bad").c_str());
    }

    font = CreateFontA(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");

    WNDCLASSA wc = {};
    wc.lpfnWndProc = onMessage;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "ChronicleWindow";
    RegisterClassA(&wc);

    //fixed size window so the layout stays simple
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT size = {0, 0, 920, 590};
    AdjustWindowRect(&size, style, FALSE);
    CreateWindowA("ChronicleWindow", "Chronicle", style, CW_USEDEFAULT, CW_USEDEFAULT,
                  size.right - size.left, size.bottom - size.top, nullptr, nullptr, instance, nullptr);

    refresh();
    if (status == 0) setStatus("Loaded your notes from " + SAVE_FILE + ".");
    else if (status == 2) setStatus(SAVE_FILE + " was damaged. It was renamed to " + SAVE_FILE + ".bad and you start empty.");
    else setStatus("No saved notes yet. Press New to write your first note.");
    ShowWindow(window, show);

    MSG message;
    while (GetMessage(&message, nullptr, 0, 0)) {
        if (IsDialogMessage(window, &message)) continue;   //lets Tab move between boxes
        TranslateMessage(&message);
        DispatchMessage(&message);
    }
    delete book;
    DeleteObject(font);
    return 0;
}
