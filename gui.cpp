//part 6: the note app window (Windows only)
//it uses the same Notebook as the menu, only the screen is different
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <cstdio>
#include "storage.h"
#include "graph.h"
using namespace std;

const string SAVE_FILE = "chronicle.dat";
const string PIN_FILE = "chronicle.pins";

//warm yellow palette
const COLORREF SIDE_BG = RGB(252, 238, 190);
const COLORREF PAPER = RGB(255, 252, 240);
const COLORREF STATUS_BG = RGB(245, 222, 150);
const COLORREF BUTTON = RGB(236, 176, 54);
const COLORREF BUTTON_LIGHT = RGB(249, 224, 156);
const COLORREF BUTTON_DOWN = RGB(204, 140, 28);
const COLORREF INK = RGB(74, 56, 24);
const COLORREF MUTED = RGB(150, 120, 70);
const COLORREF LINE = RGB(232, 210, 150);
const COLORREF ADDED = RGB(214, 238, 200);
const COLORREF REMOVED = RGB(246, 208, 198);

const int SIDE_W = 250, PANEL_W = 310, STATUS_H = 28;

enum {
    //sidebar
    ID_APP_TITLE = 100, ID_SIDE_NEW, ID_LABEL_SEARCH, ID_SEARCH, ID_TREE,
    //toolbar and editor
    ID_NEW, ID_SAVE, ID_RENAME, ID_DELETE, ID_PIN, ID_UNDO, ID_REDO, ID_EXPORT,
    ID_TITLE, ID_EDITOR, ID_DIFF_HEADER, ID_DIFF_VIEW, ID_CLOSE_COMPARE,
    //right panel
    ID_LABEL_BRANCH, ID_BRANCH, ID_NEW_BRANCH, ID_LABEL_MERGE, ID_MERGE_FROM, ID_MERGE,
    ID_LABEL_COMMIT, ID_MESSAGE, ID_COMMIT, ID_LABEL_HISTORY, ID_HISTORY, ID_RESTORE, ID_GRAPH,
    ID_LABEL_COMPARE, ID_LABEL_FROM, ID_FROM, ID_LABEL_TO, ID_TO, ID_COMPARE,
    //status bar
    ID_STATUS, ID_COUNTS,
    //prompt window
    ID_PROMPT_TEXT, ID_PROMPT_EDIT
};

const UINT WM_TREE_PICK = WM_APP + 1;   //sent after a click in the tree

Notebook* book;
HWND window;
HFONT uiFont, boldFont, titleFont, codeFont;
HBRUSH sideBrush, paperBrush, statusBrush;

string openNote;             //note shown in the editor, "" for a new one
bool comparing = false;      //true while the compare view is showing
bool fillingTree = false;    //ignore tree clicks while it is rebuilt
HashTable<bool> pins;        //pinned note names
HashTable<bool> expanded;    //tree rows the user left open

//---------- small helpers ----------

HWND control(int id) { return GetDlgItem(window, id); }

string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end = s.find_last_not_of(" \t\r\n");
    return start == string::npos ? "" : s.substr(start, end - start + 1);
}

string lower(string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return s;
}

//text of a box, with the \r that windows adds taken out
string getText(HWND h) {
    int length = GetWindowTextLengthA(h);
    string s(length + 1, '\0');
    GetWindowTextA(h, &s[0], length + 1);
    s.resize(length);
    string out;
    for (char c : s) if (c != '\r') out += c;
    return out;
}
string getText(int id) { return getText(control(id)); }

//windows edit boxes need \r\n for a new line
void setText(int id, const string& text) {
    string out;
    for (char c : text) {
        if (c == '\n') out += '\r';
        out += c;
    }
    SetWindowTextA(control(id), out.c_str());
}

void setStatus(const string& text) { SetWindowTextA(control(ID_STATUS), text.c_str()); }

string listRow(int id, int row) {
    HWND h = control(id);
    if (row < 0) return "";
    int length = (int)SendMessage(h, LB_GETTEXTLEN, row, 0);
    string s(length + 1, '\0');
    SendMessage(h, LB_GETTEXT, row, (LPARAM)&s[0]);
    s.resize(length);
    return s;
}

string comboText(int id) {
    HWND h = control(id);
    int row = (int)SendMessage(h, CB_GETCURSEL, 0, 0);
    if (row == CB_ERR) return "";
    int length = (int)SendMessage(h, CB_GETLBTEXTLEN, row, 0);
    string s(length + 1, '\0');
    SendMessage(h, CB_GETLBTEXT, row, (LPARAM)&s[0]);
    s.resize(length);
    return s;
}

void addComboRow(int id, const string& text) { SendMessageA(control(id), CB_ADDSTRING, 0, (LPARAM)text.c_str()); }

//version rows start with the 8 character commit id
string idOf(const string& row) { return row.substr(0, 8); }

string versionLabel(const Commit& c) {
    return c.id + "  " + c.time.substr(5, 11) + "  " + c.message;
}

//commits on this branch where the note was added or changed, newest first
template <typename F>
void forEachVersion(const string& name, F visit) {
    book->history([&](const Commit& c) {
        const string* now = c.notes.find(name);
        if (!now) return;
        Commit* parent = book->getCommit(c.parent1);
        const string* before = parent ? parent->notes.find(name) : nullptr;
        if (!before || *before != *now) visit(c);
    });
}

//---------- pins file: one note name per line ----------

void loadPins() {
    ifstream in(PIN_FILE);
    string name;
    while (getline(in, name)) if (!name.empty()) pins.put(name, true);
}

void savePins() {
    ofstream out(PIN_FILE);
    pins.forEach([&](const string& name, bool) { out << name << '\n'; });
}

//---------- creating controls ----------

HWND add(const char* type, const char* text, DWORD style, int id, HFONT font, DWORD exStyle = 0) {
    HWND h = CreateWindowExA(exStyle, type, text, WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10,
                             window, (HMENU)(INT_PTR)id, GetModuleHandle(nullptr), nullptr);
    SendMessage(h, WM_SETFONT, (WPARAM)font, TRUE);
    return h;
}

void addButton(const char* text, int id) { add("BUTTON", text, WS_TABSTOP | BS_OWNERDRAW, id, uiFont); }
void addLabel(const char* text, int id) { add("STATIC", text, 0, id, boldFont); }
void addInput(int id) { add("EDIT", "", WS_TABSTOP | ES_AUTOHSCROLL, id, uiFont, WS_EX_CLIENTEDGE); }

void addCombo(int id) {
    HWND h = add("COMBOBOX", "", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, id, uiFont);
    SendMessage(h, CB_SETITEMHEIGHT, (WPARAM)-1, 22);
}

void buildWindow() {
    add("STATIC", "Chronicle", 0, ID_APP_TITLE, titleFont);
    addButton("+  New note", ID_SIDE_NEW);
    addLabel("SEARCH", ID_LABEL_SEARCH);
    addInput(ID_SEARCH);

    HWND tree = add(WC_TREEVIEWA, "", WS_TABSTOP | TVS_HASBUTTONS | TVS_LINESATROOT | TVS_SHOWSELALWAYS, ID_TREE, uiFont);
    TreeView_SetBkColor(tree, PAPER);
    TreeView_SetTextColor(tree, INK);
    TreeView_SetLineColor(tree, LINE);
    TreeView_SetItemHeight(tree, 24);

    addButton("New", ID_NEW);
    addButton("Save", ID_SAVE);
    addButton("Rename", ID_RENAME);
    addButton("Delete", ID_DELETE);
    addButton("Pin", ID_PIN);
    addButton("Undo", ID_UNDO);
    addButton("Redo", ID_REDO);
    addButton("Export", ID_EXPORT);

    add("EDIT", "", WS_TABSTOP | ES_AUTOHSCROLL, ID_TITLE, titleFont);
    add("EDIT", "", WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL, ID_EDITOR, uiFont);
    SendMessage(control(ID_EDITOR), EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(4, 4));
    SendMessage(control(ID_EDITOR), EM_SETLIMITTEXT, 0, 0);

    add("STATIC", "", SS_LEFTNOWORDWRAP, ID_DIFF_HEADER, boldFont);
    add("LISTBOX", "", WS_VSCROLL | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT | LBS_NOSEL,
        ID_DIFF_VIEW, codeFont, WS_EX_CLIENTEDGE);
    addButton("Back to note", ID_CLOSE_COMPARE);

    addLabel("BRANCH", ID_LABEL_BRANCH);
    addCombo(ID_BRANCH);
    addButton("New branch", ID_NEW_BRANCH);
    addLabel("MERGE INTO THIS BRANCH", ID_LABEL_MERGE);
    addCombo(ID_MERGE_FROM);
    addButton("Merge", ID_MERGE);
    addLabel("COMMIT", ID_LABEL_COMMIT);
    addInput(ID_MESSAGE);
    addButton("Commit", ID_COMMIT);
    addLabel("HISTORY OF THIS BRANCH", ID_LABEL_HISTORY);
    add("LISTBOX", "", WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, ID_HISTORY, uiFont, WS_EX_CLIENTEDGE);
    SendMessage(control(ID_HISTORY), LB_SETHORIZONTALEXTENT, 700, 0);
    addButton("Restore", ID_RESTORE);
    addButton("Graph", ID_GRAPH);
    addLabel("COMPARE THIS NOTE", ID_LABEL_COMPARE);
    add("STATIC", "From", 0, ID_LABEL_FROM, uiFont);
    addCombo(ID_FROM);
    add("STATIC", "To", 0, ID_LABEL_TO, uiFont);
    addCombo(ID_TO);
    addButton("Compare", ID_COMPARE);

    add("STATIC", "", SS_LEFTNOWORDWRAP, ID_STATUS, uiFont);
    add("STATIC", "", SS_RIGHT, ID_COUNTS, uiFont);
}

//---------- layout, run again whenever the window is resized ----------

void place(int id, int x, int y, int width, int height) { MoveWindow(control(id), x, y, width, height, TRUE); }

void layout() {
    RECT r;
    GetClientRect(window, &r);
    int W = r.right, H = r.bottom;
    int bottom = H - STATUS_H - 12;

    //sidebar
    place(ID_APP_TITLE, 16, 12, SIDE_W - 28, 34);
    place(ID_SIDE_NEW, 12, 52, SIDE_W - 24, 32);
    place(ID_LABEL_SEARCH, 12, 96, SIDE_W - 24, 18);
    place(ID_SEARCH, 12, 116, SIDE_W - 24, 28);
    place(ID_TREE, 12, 152, SIDE_W - 24, bottom - 152);

    //toolbar and editor in the middle
    int cx = SIDE_W + 16, cw = W - SIDE_W - PANEL_W - 32;
    int toolbar[] = {ID_NEW, ID_SAVE, ID_RENAME, ID_DELETE, ID_PIN, ID_UNDO, ID_REDO, ID_EXPORT};
    for (int i = 0; i < 8; i++) place(toolbar[i], cx + i * 74, 12, 68, 30);
    place(ID_TITLE, cx, 56, cw, 36);
    place(ID_EDITOR, cx, 104, cw, bottom - 104);
    place(ID_DIFF_HEADER, cx, 62, cw - 130, 24);
    place(ID_CLOSE_COMPARE, cx + cw - 120, 58, 120, 30);
    place(ID_DIFF_VIEW, cx, 104, cw, bottom - 104);

    //right panel, compare sits at the bottom and history takes the rest
    int px = W - PANEL_W + 12, pw = PANEL_W - 24;
    place(ID_LABEL_BRANCH, px, 14, pw, 18);
    place(ID_BRANCH, px, 34, pw - 106, 200);
    place(ID_NEW_BRANCH, px + pw - 100, 33, 100, 30);
    place(ID_LABEL_MERGE, px, 72, pw, 18);
    place(ID_MERGE_FROM, px, 92, pw - 106, 200);
    place(ID_MERGE, px + pw - 100, 91, 100, 30);
    place(ID_LABEL_COMMIT, px, 130, pw, 18);
    place(ID_MESSAGE, px, 150, pw - 106, 28);
    place(ID_COMMIT, px + pw - 100, 149, 100, 30);
    place(ID_LABEL_HISTORY, px, 188, pw, 18);

    int compareY = bottom - 30;
    int toY = compareY - 36, fromY = toY - 34;
    int compareLabelY = fromY - 24;
    int historyButtonsY = compareLabelY - 44;
    place(ID_HISTORY, px, 208, pw, historyButtonsY - 8 - 208);
    place(ID_RESTORE, px, historyButtonsY, (pw - 6) / 2, 30);
    place(ID_GRAPH, px + (pw + 6) / 2, historyButtonsY, (pw - 6) / 2, 30);
    place(ID_LABEL_COMPARE, px, compareLabelY, pw, 18);
    place(ID_LABEL_FROM, px, fromY + 4, 40, 20);
    place(ID_FROM, px + 44, fromY, pw - 44, 200);
    place(ID_LABEL_TO, px, toY + 4, 40, 20);
    place(ID_TO, px + 44, toY, pw - 44, 200);
    place(ID_COMPARE, px, compareY, pw, 30);

    //status bar
    place(ID_STATUS, 14, H - STATUS_H + 5, W / 2, 20);
    place(ID_COUNTS, W / 2, H - STATUS_H + 5, W / 2 - 14, 20);
    InvalidateRect(window, nullptr, TRUE);
}

void paintBackground(HDC dc) {
    RECT r;
    GetClientRect(window, &r);
    RECT middle = {SIDE_W, 0, r.right - PANEL_W, r.bottom - STATUS_H};
    FillRect(dc, &middle, paperBrush);
    RECT status = {0, r.bottom - STATUS_H, r.right, r.bottom};
    FillRect(dc, &status, statusBrush);

    HPEN pen = CreatePen(PS_SOLID, 1, LINE);
    HGDIOBJ old = SelectObject(dc, pen);
    MoveToEx(dc, SIDE_W + 16, 96, nullptr);          //line under the note title
    LineTo(dc, r.right - PANEL_W - 16, 96);
    MoveToEx(dc, SIDE_W, 0, nullptr);
    LineTo(dc, SIDE_W, r.bottom - STATUS_H);
    MoveToEx(dc, r.right - PANEL_W, 0, nullptr);
    LineTo(dc, r.right - PANEL_W, r.bottom - STATUS_H);
    SelectObject(dc, old);
    DeleteObject(pen);
}

//flat rounded buttons; the main actions are a stronger yellow
void drawButton(DRAWITEMSTRUCT* d) {
    int id = d->CtlID;
    bool strong = id == ID_SIDE_NEW || id == ID_SAVE || id == ID_COMMIT || id == ID_COMPARE || id == IDOK;
    bool onPaper = (id >= ID_NEW && id <= ID_EXPORT) || id == ID_CLOSE_COMPARE;
    bool down = d->itemState & ODS_SELECTED;

    FillRect(d->hDC, &d->rcItem, onPaper ? paperBrush : sideBrush);
    HBRUSH brush = CreateSolidBrush(down ? BUTTON_DOWN : (strong ? BUTTON : BUTTON_LIGHT));
    HPEN pen = CreatePen(PS_SOLID, 1, BUTTON_DOWN);
    HGDIOBJ oldBrush = SelectObject(d->hDC, brush);
    HGDIOBJ oldPen = SelectObject(d->hDC, pen);
    RoundRect(d->hDC, d->rcItem.left, d->rcItem.top, d->rcItem.right, d->rcItem.bottom, 10, 10);
    SelectObject(d->hDC, oldBrush);
    SelectObject(d->hDC, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);

    char text[64];
    GetWindowTextA(d->hwndItem, text, sizeof text);
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, INK);
    SelectObject(d->hDC, strong ? boldFont : uiFont);
    DrawTextA(d->hDC, text, -1, &d->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

//diff lines: green for added, red for removed
void drawDiffLine(DRAWITEMSTRUCT* d) {
    if (d->itemID == (UINT)-1) return;
    string line = listRow(ID_DIFF_VIEW, d->itemID);
    char kind = line.empty() ? ' ' : line[0];
    HBRUSH brush = CreateSolidBrush(kind == '+' ? ADDED : kind == '-' ? REMOVED : PAPER);
    FillRect(d->hDC, &d->rcItem, brush);
    DeleteObject(brush);

    RECT text = d->rcItem;
    text.left += 10;
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, INK);
    SelectObject(d->hDC, codeFont);
    DrawTextA(d->hDC, line.c_str(), -1, &text, DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_EXPANDTABS);
}

//---------- a small "type a name" popup ----------

bool promptDone, promptOk;
string promptAnswer;

LRESULT CALLBACK onPromptMessage(HWND h, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK) {
            promptAnswer = trim(getText(GetDlgItem(h, ID_PROMPT_EDIT)));
            promptOk = true;
            promptDone = true;
        } else if (LOWORD(wParam) == IDCANCEL) {
            promptDone = true;
        }
        return 0;
    case WM_CLOSE:
        promptDone = true;
        return 0;
    case WM_DRAWITEM:
        drawButton((DRAWITEMSTRUCT*)lParam);
        return TRUE;
    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)wParam, SIDE_BG);
        SetTextColor((HDC)wParam, INK);
        return (LRESULT)sideBrush;
    case WM_CTLCOLOREDIT:
        SetBkColor((HDC)wParam, PAPER);
        SetTextColor((HDC)wParam, INK);
        return (LRESULT)paperBrush;
    }
    return DefWindowProcA(h, msg, wParam, lParam);
}

//returns false if the user cancels
bool askFor(const string& title, const string& question, const string& start, string& answer) {
    RECT r;
    GetWindowRect(window, &r);
    int x = (r.left + r.right) / 2 - 200, y = (r.top + r.bottom) / 2 - 90;
    HWND popup = CreateWindowExA(WS_EX_DLGMODALFRAME, "ChroniclePrompt", title.c_str(),
                                 WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, 400, 180,
                                 window, nullptr, GetModuleHandle(nullptr), nullptr);
    struct Part { const char* type; const char* text; DWORD style; int id; int x, y, w, h; };
    Part parts[] = {
        {"STATIC", question.c_str(), 0, ID_PROMPT_TEXT, 16, 14, 360, 20},
        {"EDIT", start.c_str(), WS_TABSTOP | ES_AUTOHSCROLL, ID_PROMPT_EDIT, 16, 40, 352, 28},
        {"BUTTON", "OK", WS_TABSTOP | BS_OWNERDRAW, IDOK, 176, 84, 90, 30},
        {"BUTTON", "Cancel", WS_TABSTOP | BS_OWNERDRAW, IDCANCEL, 278, 84, 90, 30},
    };
    for (Part& p : parts) {
        HWND c = CreateWindowExA(p.id == ID_PROMPT_EDIT ? WS_EX_CLIENTEDGE : 0, p.type, p.text,
                                 WS_CHILD | WS_VISIBLE | p.style, p.x, p.y, p.w, p.h,
                                 popup, (HMENU)(INT_PTR)p.id, GetModuleHandle(nullptr), nullptr);
        SendMessage(c, WM_SETFONT, (WPARAM)uiFont, TRUE);
    }
    HWND edit = GetDlgItem(popup, ID_PROMPT_EDIT);
    SendMessage(edit, EM_SETSEL, 0, -1);

    promptDone = promptOk = false;
    EnableWindow(window, FALSE);
    ShowWindow(popup, SW_SHOW);
    SetFocus(edit);

    //run our own message loop until OK or Cancel
    MSG msg;
    while (!promptDone && GetMessage(&msg, nullptr, 0, 0)) {
        if (IsDialogMessage(popup, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    EnableWindow(window, TRUE);
    DestroyWindow(popup);
    SetForegroundWindow(window);
    answer = promptAnswer;
    return promptOk && !answer.empty();
}

//---------- filling the screen from the notebook ----------

void updateCounts() {
    string text = getText(ID_EDITOR);
    int words = 0;
    bool inWord = false;
    for (char c : text) {
        bool letter = c != ' ' && c != '\n' && c != '\t';
        if (letter && !inWord) words++;
        inWord = letter;
    }
    const string* stored = book->findNote(openNote);
    bool saved = trim(getText(ID_TITLE)) == openNote && stored && *stored == text;
    if (openNote.empty() && text.empty() && getText(ID_TITLE).empty()) saved = true;

    string counts = to_string(words) + " words   |   " + to_string(text.size()) + " characters   |   " +
                    (saved ? "saved" : "not saved yet (Ctrl+S)");
    SetWindowTextA(control(ID_COUNTS), counts.c_str());
}

HTREEITEM addTreeRow(HTREEITEM parent, const string& text, bool bold) {
    TVINSERTSTRUCTA row = {};
    row.hParent = parent;
    row.hInsertAfter = TVI_LAST;
    row.item.mask = TVIF_TEXT | TVIF_STATE;
    row.item.pszText = (char*)text.c_str();
    row.item.state = bold ? TVIS_BOLD : 0;
    row.item.stateMask = TVIS_BOLD;
    return (HTREEITEM)SendMessageA(control(ID_TREE), TVM_INSERTITEMA, 0, (LPARAM)&row);
}

string treeText(HTREEITEM item) {
    char buffer[512] = "";
    TVITEMA info = {};
    info.mask = TVIF_TEXT;
    info.hItem = item;
    info.pszText = buffer;
    info.cchTextMax = sizeof buffer;
    SendMessageA(control(ID_TREE), TVM_GETITEMA, 0, (LPARAM)&info);
    return buffer;
}

//note which groups and notes are open, so a rebuild keeps them open
void rememberExpanded() {
    HWND tree = control(ID_TREE);
    for (HTREEITEM group = TreeView_GetRoot(tree); group; group = TreeView_GetNextSibling(tree, group)) {
        auto remember = [&](HTREEITEM item, const string& key) {
            if (TreeView_GetItemState(tree, item, TVIS_EXPANDED) & TVIS_EXPANDED) expanded.put(key, true);
            else expanded.remove(key);
        };
        remember(group, "group:" + treeText(group));
        for (HTREEITEM note = TreeView_GetChild(tree, group); note; note = TreeView_GetNextSibling(tree, note))
            if (TreeView_GetChild(tree, note)) remember(note, treeText(note));
    }
}

//groups: pinned and all notes; each note opens to show its versions
void fillTree() {
    HWND tree = control(ID_TREE);
    rememberExpanded();
    fillingTree = true;
    TreeView_DeleteAllItems(tree);

    HTREEITEM pinnedGroup = addTreeRow(TVI_ROOT, "Pinned", true);
    HTREEITEM notesGroup = addTreeRow(TVI_ROOT, "Notes", true);
    HTREEITEM openRow = nullptr;
    string search = lower(trim(getText(ID_SEARCH)));

    book->notes().forEach([&](const string& name, const string& text) {
        if (!search.empty() && lower(name).find(search) == string::npos && lower(text).find(search) == string::npos) return;
        HTREEITEM row = addTreeRow(pins.contains(name) ? pinnedGroup : notesGroup, name, false);
        forEachVersion(name, [&](const Commit& c) { addTreeRow(row, versionLabel(c), false); });
        if (expanded.contains(name)) TreeView_Expand(tree, row, TVE_EXPAND);
        if (name == openNote) openRow = row;
    });

    if (!TreeView_GetChild(tree, pinnedGroup)) TreeView_DeleteItem(tree, pinnedGroup);
    else if (expanded.contains("group:Pinned")) TreeView_Expand(tree, pinnedGroup, TVE_EXPAND);
    if (expanded.contains("group:Notes")) TreeView_Expand(tree, notesGroup, TVE_EXPAND);
    TreeView_SelectItem(tree, openRow);
    fillingTree = false;
}

//"From" lists the note's versions, "To" adds the current text on top
void fillCompareChoices() {
    SendMessage(control(ID_FROM), CB_RESETCONTENT, 0, 0);
    SendMessage(control(ID_TO), CB_RESETCONTENT, 0, 0);
    addComboRow(ID_TO, "Current text");
    forEachVersion(openNote, [&](const Commit& c) {
        addComboRow(ID_FROM, versionLabel(c));
        addComboRow(ID_TO, versionLabel(c));
    });
    SendMessage(control(ID_FROM), CB_SETCURSEL, 0, 0);
    SendMessage(control(ID_TO), CB_SETCURSEL, 0, 0);
}

//redraw everything from the notebook and save it to disk
void refresh() {
    Notebook& nb = *book;
    SendMessage(control(ID_BRANCH), CB_RESETCONTENT, 0, 0);
    SendMessage(control(ID_MERGE_FROM), CB_RESETCONTENT, 0, 0);
    nb.forEachBranch([&](const string& name, const string&) {
        addComboRow(ID_BRANCH, name);
        if (name != nb.currentBranch()) addComboRow(ID_MERGE_FROM, name);
    });
    int row = (int)SendMessageA(control(ID_BRANCH), CB_FINDSTRINGEXACT, -1, (LPARAM)nb.currentBranch().c_str());
    SendMessage(control(ID_BRANCH), CB_SETCURSEL, row, 0);
    SendMessage(control(ID_MERGE_FROM), CB_SETCURSEL, 0, 0);

    HWND history = control(ID_HISTORY);
    SendMessage(history, LB_RESETCONTENT, 0, 0);
    nb.history([&](const Commit& c) {
        string text = versionLabel(c) + (c.parent2.empty() ? "" : "  (merge)");
        SendMessageA(history, LB_ADDSTRING, 0, (LPARAM)text.c_str());
    });

    fillTree();
    fillCompareChoices();
    updateCounts();

    string title = "Chronicle  -  branch " + nb.currentBranch();
    if (nb.hasUncommittedChanges()) title += "  (uncommitted changes)";
    SetWindowTextA(window, title.c_str());

    if (!saveNotebook(nb, SAVE_FILE)) setStatus("Could not write " + SAVE_FILE + ".");
    savePins();
}

void showCompareView(bool on) {
    comparing = on;
    int editorParts[] = {ID_TITLE, ID_EDITOR};
    int compareParts[] = {ID_DIFF_HEADER, ID_DIFF_VIEW, ID_CLOSE_COMPARE};
    for (int id : editorParts) ShowWindow(control(id), on ? SW_HIDE : SW_SHOW);
    for (int id : compareParts) ShowWindow(control(id), on ? SW_SHOW : SW_HIDE);
    InvalidateRect(window, nullptr, TRUE);
}

//put a note in the editor, or an empty page if it is gone
void showNote(const string& name) {
    const string* text = book->findNote(name);
    openNote = text ? name : "";
    setText(ID_TITLE, openNote);
    setText(ID_EDITOR, text ? *text : "");
    SetWindowTextA(control(ID_PIN), pins.contains(openNote) ? "Unpin" : "Pin");
    showCompareView(false);
    fillTree();
    fillCompareChoices();
    updateCounts();
}

//---------- actions ----------

//write the editor into the notebook; false if it could not
bool saveEditor() {
    Notebook& nb = *book;
    string title = trim(getText(ID_TITLE));
    string text = getText(ID_EDITOR);

    if (title.empty()) {
        if (text.empty()) return true;
        setStatus("Give the note a title first.");
        SetFocus(control(ID_TITLE));
        return false;
    }
    if (title != openNote && nb.findNote(title)) {
        setStatus("There is already a note called '" + title + "'.");
        return false;
    }
    const string* stored = nb.findNote(title);
    if (title == openNote && stored && *stored == text) return true;   //nothing changed

    nb.saveNote(title, text);
    if (!openNote.empty() && title != openNote) {   //the title was edited, so it is a rename
        nb.deleteNote(openNote);
        if (pins.remove(openNote)) pins.put(title, true);
    }
    openNote = title;
    refresh();
    setStatus("Saved '" + title + "'.");
    return true;
}

void compare(const string& name, const string& fromId, const string& toId) {
    string out;
    const char* msg[] = {"", "This note has no committed versions yet. Commit it first.",
                         "That version was not found.", "That note is in neither version."};
    int result = book->diff(name, fromId, toId, out);
    if (result != 0) { setStatus(msg[result]); return; }

    HWND view = control(ID_DIFF_VIEW);
    SendMessage(view, LB_RESETCONTENT, 0, 0);
    int added = 0, removed = 0;
    size_t start = 0;
    while (start < out.size()) {
        size_t end = out.find('\n', start);
        if (end == string::npos) end = out.size();
        string line = out.substr(start, end - start);
        if (line[0] == '+') added++;
        if (line[0] == '-') removed++;
        SendMessageA(view, LB_ADDSTRING, 0, (LPARAM)line.c_str());
        start = end + 1;
    }
    string header = "'" + name + "'   " + fromId + "  ->  " + (toId.empty() ? "current text" : toId) +
                    "      +" + to_string(added) + " added   -" + to_string(removed) + " removed";
    SetWindowTextA(control(ID_DIFF_HEADER), header.c_str());
    showCompareView(true);
    setStatus(added + removed == 0 ? "No differences." : "Green lines were added, red lines were removed.");
}

//turn a note name into a safe file name
string fileNameFor(const string& name) {
    string out;
    for (char c : name) out += (string("\\/:*?\"<>|").find(c) == string::npos) ? c : '_';
    return out + ".txt";
}

void onButton(int id) {
    Notebook& nb = *book;
    string answer;

    switch (id) {
    case ID_SIDE_NEW:
    case ID_NEW:
        if (!saveEditor()) break;
        showNote("");
        SetFocus(control(ID_TITLE));
        setStatus("Type a title and some text. Ctrl+S saves.");
        break;
    case ID_SAVE:
        if (saveEditor()) setStatus(openNote.empty() ? "Nothing to save." : "Saved '" + openNote + "'.");
        break;
    case ID_RENAME:
        if (openNote.empty()) { setStatus("Open a note to rename it."); break; }
        if (!saveEditor() || !askFor("Rename note", "New name for '" + openNote + "':", openNote, answer)) break;
        setText(ID_TITLE, answer);
        saveEditor();
        break;
    case ID_DELETE: {
        if (openNote.empty()) { setStatus("Open a note to delete it."); break; }
        string question = "Delete '" + openNote + "'? You can still undo it.";
        if (MessageBoxA(window, question.c_str(), "Delete note", MB_YESNO | MB_ICONQUESTION) != IDYES) break;
        string name = openNote;
        nb.deleteNote(name);
        pins.remove(name);
        showNote("");
        refresh();
        setStatus("Deleted '" + name + "'.");
        break;
    }
    case ID_PIN:
        if (openNote.empty() && !saveEditor()) break;
        if (openNote.empty()) { setStatus("Save the note before pinning it."); break; }
        if (pins.contains(openNote)) pins.remove(openNote);
        else pins.put(openNote, true);
        SetWindowTextA(control(ID_PIN), pins.contains(openNote) ? "Unpin" : "Pin");
        refresh();
        setStatus(pins.contains(openNote) ? "Pinned to the top." : "Unpinned.");
        break;
    case ID_UNDO:
    case ID_REDO: {
        if (!saveEditor()) break;
        bool done = (id == ID_UNDO) ? nb.undo() : nb.redo();
        showNote(openNote);
        refresh();
        if (id == ID_UNDO) setStatus(done ? "Undone." : "Nothing to undo.");
        else setStatus(done ? "Redone." : "Nothing to redo.");
        break;
    }
    case ID_EXPORT: {
        if (openNote.empty()) { setStatus("Open a note to export it."); break; }
        string file = fileNameFor(openNote);
        ofstream out(file);
        out << getText(ID_EDITOR);
        setStatus(out ? "Wrote " + file + " next to the program." : "Could not write " + file + ".");
        break;
    }
    case ID_CLOSE_COMPARE:
        showCompareView(false);
        setStatus("");
        break;
    case ID_NEW_BRANCH: {
        const char* msg[] = {"Branch created. Pick it in the Branch list to switch to it.",
                             "Branch name must be one word.", "That branch already exists.", "Commit something first."};
        if (!askFor("New branch", "Name for the new branch (one word):", "", answer)) break;
        int result = nb.createBranch(answer);
        refresh();
        setStatus(msg[result]);
        break;
    }
    case ID_MERGE: {
        string other = comboText(ID_MERGE_FROM);
        if (other.empty()) { setStatus("Make another branch first."); break; }
        if (!saveEditor()) break;
        string newId;
        int clashes = nb.merge(other, newId);
        showNote(openNote);
        refresh();
        if (clashes < 0) setStatus("Cannot merge. Commit your changes first, or it is already merged.");
        else setStatus("Merged as " + newId + ". " + to_string(clashes) + " note(s) changed on both sides, theirs kept.");
        break;
    }
    case ID_COMMIT: {
        if (!saveEditor()) break;
        if (!nb.hasUncommittedChanges()) { setStatus("Nothing changed since the last commit."); break; }
        string newId = nb.commit(trim(getText(ID_MESSAGE)));
        setText(ID_MESSAGE, "");
        refresh();
        setStatus("Committed " + newId + ".");
        break;
    }
    case ID_RESTORE: {
        string commitId = idOf(listRow(ID_HISTORY, (int)SendMessage(control(ID_HISTORY), LB_GETCURSEL, 0, 0)));
        if (!saveEditor()) break;
        const char* msg[] = {"Notes restored. Commit to keep them.", "Pick a commit in the history first.",
                             "You have unsaved edits. Commit or undo them first."};
        int result = nb.restore(commitId);
        showNote(openNote);
        refresh();
        setStatus(msg[result]);
        break;
    }
    case ID_GRAPH:
        exportGraph(nb, "graph.html");
        ShellExecuteA(window, "open", "graph.html", nullptr, nullptr, SW_SHOWNORMAL);
        setStatus("Opened graph.html in your browser.");
        break;
    case ID_COMPARE: {
        if (openNote.empty()) { setStatus("Open a note to compare its versions."); break; }
        if (!saveEditor()) break;
        string from = comboText(ID_FROM);
        string to = comboText(ID_TO);
        if (from.empty()) { setStatus("This note has no committed versions yet. Commit it first."); break; }
        compare(openNote, idOf(from), to == "Current text" ? "" : idOf(to));
        break;
    }
    case IDOK:   //enter key in a one-line box
        if (GetFocus() == control(ID_MESSAGE)) onButton(ID_COMMIT);
        else if (GetFocus() == control(ID_TITLE)) SetFocus(control(ID_EDITOR));
        break;
    }
}

//a click in the tree: a note opens it, a version compares it with now
void onTreePick() {
    HWND tree = control(ID_TREE);
    HTREEITEM item = TreeView_GetSelection(tree);
    if (!item) return;
    HTREEITEM parent = TreeView_GetParent(tree, item);
    if (!parent) return;   //a group row

    bool isVersion = TreeView_GetParent(tree, parent) != nullptr;
    string name = treeText(isVersion ? parent : item);
    if (name != openNote || comparing) {
        if (!saveEditor()) return;
        showNote(name);
    }
    if (isVersion) compare(name, idOf(treeText(item)), "");
}

void onBranchPicked() {
    string picked = comboText(ID_BRANCH);
    if (picked.empty() || picked == book->currentBranch()) return;
    if (!saveEditor()) { refresh(); return; }
    const char* msg[] = {"Switched to ", "No such branch: ", "Commit or undo your changes before switching to "};
    int result = book->switchBranch(picked);
    showNote(openNote);
    refresh();
    setStatus(msg[result] + picked + ".");
}

//---------- window messages ----------

LRESULT CALLBACK onMessage(HWND h, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        window = h;
        buildWindow();
        return 0;
    case WM_SIZE:
        layout();
        return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lParam)->ptMinTrackSize = {1200, 640};
        return 0;
    case WM_ERASEBKGND: {
        RECT r;
        GetClientRect(h, &r);
        FillRect((HDC)wParam, &r, sideBrush);
        paintBackground((HDC)wParam);
        return 1;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam), event = HIWORD(wParam);
        if (id == ID_SEARCH && event == EN_CHANGE) fillTree();
        else if ((id == ID_EDITOR || id == ID_TITLE) && event == EN_CHANGE) updateCounts();
        else if (id == ID_BRANCH && event == CBN_SELCHANGE) onBranchPicked();
        else if (event == BN_CLICKED) onButton(id);
        return 0;
    }
    case WM_NOTIFY: {
        NMHDR* note = (NMHDR*)lParam;
        if (note->idFrom == ID_TREE && (note->code == TVN_SELCHANGEDA || note->code == TVN_SELCHANGEDW) && !fillingTree)
            PostMessage(h, WM_TREE_PICK, 0, 0);   //act after the tree finishes its own work
        return 0;
    }
    case WM_TREE_PICK:
        onTreePick();
        return 0;
    case WM_MEASUREITEM:
        ((MEASUREITEMSTRUCT*)lParam)->itemHeight = 22;
        return TRUE;
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* d = (DRAWITEMSTRUCT*)lParam;
        if (d->CtlType == ODT_BUTTON) drawButton(d);
        else drawDiffLine(d);
        return TRUE;
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        SetBkColor((HDC)wParam, PAPER);
        SetTextColor((HDC)wParam, INK);
        return (LRESULT)paperBrush;
    case WM_CTLCOLORSTATIC: {
        int id = GetDlgCtrlID((HWND)lParam);
        bool status = id == ID_STATUS || id == ID_COUNTS;
        bool label = id == ID_LABEL_SEARCH || (id >= ID_LABEL_BRANCH && id <= ID_LABEL_COMPARE);
        SetBkMode((HDC)wParam, TRANSPARENT);
        SetTextColor((HDC)wParam, label ? MUTED : INK);
        if (status) return (LRESULT)statusBrush;
        if (id == ID_DIFF_HEADER) return (LRESULT)paperBrush;
        return (LRESULT)sideBrush;
    }
    case WM_CLOSE:
        if (!saveEditor() && MessageBoxA(h, "This note has no title, so it was not saved. Close anyway?",
                                         "Chronicle", MB_YESNO | MB_ICONWARNING) != IDYES) return 0;
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        saveNotebook(*book, SAVE_FILE);
        savePins();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(h, msg, wParam, lParam);
}

//shortcuts: Ctrl+S save, Ctrl+N new note, Ctrl+F search, Ctrl+A select all
bool handleShortcut(MSG& msg) {
    if (msg.message != WM_KEYDOWN || GetKeyState(VK_CONTROL) >= 0) return false;
    if (msg.wParam == 'S') onButton(ID_SAVE);
    else if (msg.wParam == 'N') onButton(ID_NEW);
    else if (msg.wParam == 'F') SetFocus(control(ID_SEARCH));
    else if (msg.wParam == 'A') SendMessage(GetFocus(), EM_SETSEL, 0, -1);
    else return false;
    return true;
}

HFONT makeFont(int size, int weight, const char* face) {
    return CreateFontA(-size, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    INITCOMMONCONTROLSEX controls = {sizeof controls, ICC_TREEVIEW_CLASSES};
    InitCommonControlsEx(&controls);

    book = new Notebook;
    int status = loadNotebook(*book, SAVE_FILE);
    if (status == 2) {
        //keep the damaged file aside and start fresh
        delete book;
        book = new Notebook;
        rename(SAVE_FILE.c_str(), (SAVE_FILE + ".bad").c_str());
    }
    loadPins();
    expanded.put("group:Pinned", true);
    expanded.put("group:Notes", true);

    uiFont = makeFont(15, FW_NORMAL, "Segoe UI");
    boldFont = makeFont(14, FW_SEMIBOLD, "Segoe UI");
    titleFont = makeFont(24, FW_SEMIBOLD, "Segoe UI");
    codeFont = makeFont(15, FW_NORMAL, "Consolas");
    sideBrush = CreateSolidBrush(SIDE_BG);
    paperBrush = CreateSolidBrush(PAPER);
    statusBrush = CreateSolidBrush(STATUS_BG);

    WNDCLASSA wc = {};
    wc.lpfnWndProc = onMessage;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.lpszClassName = "ChronicleWindow";
    RegisterClassA(&wc);

    wc.lpfnWndProc = onPromptMessage;
    wc.hbrBackground = sideBrush;
    wc.lpszClassName = "ChroniclePrompt";
    RegisterClassA(&wc);

    CreateWindowA("ChronicleWindow", "Chronicle", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
                  1280, 760, nullptr, nullptr, instance, nullptr);
    showCompareView(false);
    showNote("");
    refresh();
    if (status == 0) setStatus("Loaded your notes from " + SAVE_FILE + ".");
    else if (status == 2) setStatus(SAVE_FILE + " was damaged. It was renamed to " + SAVE_FILE + ".bad and you start empty.");
    else setStatus("No saved notes yet. Press New note to write your first one.");
    ShowWindow(window, show);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        if (handleShortcut(msg)) continue;
        if (IsDialogMessage(window, &msg)) continue;   //lets Tab move between boxes
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    delete book;
    return 0;
}
