//part 5a: line and character diff using LCS (dynamic programming)
#pragma once
#include <string>
#include <algorithm>
using namespace std;

static string* splitLines(const string& text, int& n) {
    n = 0;
    if (text.empty()) return new string[1];

    n = 1;
    for (char c : text) if (c == '\n') n++;

    string* lines = new string[n];
    int i = 0;
    for (char c : text) {
        if (c == '\n') i++;
        else lines[i] += c;
    }
    return lines;
}

//same LCS idea on the characters of one changed line
//marks look like milk[+s] or mi[-l]k, returns false if the lines share too little
bool diffChars(const string& a, const string& b, string& out) {
    int n = a.size(), m = b.size();
    if ((long long)n * m > 4000000) return false;   //table would be too big

    int* dp = new int[(n + 1) * (m + 1)]();
    auto at = [&](int i, int j) -> int& { return dp[i * (m + 1) + j]; };
    for (int i = n - 1; i >= 0; i--)
        for (int j = m - 1; j >= 0; j--)
            at(i, j) = (a[i] == b[j]) ? at(i + 1, j + 1) + 1 : max(at(i + 1, j), at(i, j + 1));

    //less than half in common reads better as a whole removed and added line
    if (at(0, 0) * 2 < max(n, m)) {
        delete[] dp;
        return false;
    }

    out = "";
    char mode = ' ';   //' ' same, '-' removed, '+' added
    auto put = [&](char kind, char c) {
        if (kind != mode) {
            if (mode != ' ') out += ']';
            if (kind != ' ') out += string("[") + kind;
            mode = kind;
        }
        out += c;
    };
    int i = 0, j = 0;
    while (i < n || j < m) {
        if (i < n && j < m && a[i] == b[j]) {
            put(' ', a[i]);
            i++; j++;
        } else if (i < n && (j == m || at(i + 1, j) >= at(i, j + 1))) {
            put('-', a[i++]);
        } else {
            put('+', b[j++]);
        }
    }
    if (mode != ' ') out += ']';

    delete[] dp;
    return true;
}

string diffLines(const string& oldText, const string& newText) {
    int n, m;
    string* a = splitLines(oldText, n);
    string* b = splitLines(newText, m);

    //too many lines for the table, so show old lines out and new lines in
    if ((long long)(n + 1) * (m + 1) > 25000000) {
        string out = "  (too long to compare line by line)\n";
        for (int i = 0; i < n; i++) out += "- " + a[i] + "\n";
        for (int j = 0; j < m; j++) out += "+ " + b[j] + "\n";
        delete[] a;
        delete[] b;
        return out;
    }

    //dp[i][j] = LCS length of a[i..] and b[j..]
    int* dp = new int[(n + 1) * (m + 1)]();
    auto at = [&](int i, int j) -> int& { return dp[i * (m + 1) + j]; };

    for (int i = n - 1; i >= 0; i--)
        for (int j = m - 1; j >= 0; j--)
            at(i, j) = (a[i] == b[j]) ? at(i + 1, j + 1) + 1 : max(at(i + 1, j), at(i, j + 1));

    string out, marked;
    int i = 0, j = 0;
    while (i < n || j < m) {
        if (i < n && j < m && a[i] == b[j]) {
            out += "  " + a[i] + "\n";
            i++; j++;
        } else if (i < n && j < m && at(i + 1, j + 1) == at(i, j) && diffChars(a[i], b[j], marked)) {
            //one line turned into another, show which characters changed
            out += "~ " + marked + "\n";
            i++; j++;
        } else if (i < n && (j == m || at(i + 1, j) >= at(i, j + 1))) {
            out += "- " + a[i] + "\n";
            i++;
        } else {
            out += "+ " + b[j] + "\n";
            j++;
        }
    }

    delete[] a;
    delete[] b;
    delete[] dp;
    return out;
}
