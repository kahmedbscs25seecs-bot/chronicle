//part 5a: line diff using LCS (dynamic programming)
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

string diffLines(const string& oldText, const string& newText) {
    int n, m;
    string* a = splitLines(oldText, n);
    string* b = splitLines(newText, m);

    //dp[i][j] = LCS length of a[i..] and b[j..]
    int* dp = new int[(n + 1) * (m + 1)]();
    auto at = [&](int i, int j) -> int& { return dp[i * (m + 1) + j]; };

    for (int i = n - 1; i >= 0; i--)
        for (int j = m - 1; j >= 0; j--)
            at(i, j) = (a[i] == b[j]) ? at(i + 1, j + 1) + 1 : max(at(i + 1, j), at(i, j + 1));

    string out;
    int i = 0, j = 0;
    while (i < n || j < m) {
        if (i < n && j < m && a[i] == b[j]) {
            out += "  " + a[i] + "\n";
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
