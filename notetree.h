//part 2: binary search tree of notes, sorted by name
#pragma once
#include <string>
using namespace std;

class NoteTree {
    struct Node {
        string name, content;
        Node* left;
        Node* right;
    };

    Node* root = nullptr;
    int count = 0;

    static Node* copyOf(Node* n) {
        if (!n) return nullptr;
        return new Node{n->name, n->content, copyOf(n->left), copyOf(n->right)};
    }

    static void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    template <typename F>
    static void inorder(Node* n, F& visit) {
        if (!n) return;
        inorder(n->left, visit);
        visit(n->name, n->content);
        inorder(n->right, visit);
    }

    Node* removeFrom(Node* n, const string& name, bool& removed) {
        if (!n) return nullptr;

        if (name < n->name) {
            n->left = removeFrom(n->left, name, removed);
        } else if (name > n->name) {
            n->right = removeFrom(n->right, name, removed);
        } else {
            removed = true;
            if (!n->left || !n->right) {
                Node* child = n->left ? n->left : n->right;
                delete n;
                return child;
            }
            //two children: take the smallest name from the right side
            Node* next = n->right;
            while (next->left) next = next->left;
            n->name = next->name;
            n->content = next->content;
            bool ignore = false;
            n->right = removeFrom(n->right, next->name, ignore);
        }
        return n;
    }

public:
    NoteTree() {}
    NoteTree(const NoteTree& other) : root(copyOf(other.root)), count(other.count) {}

    NoteTree& operator=(const NoteTree& other) {
        if (this != &other) {
            destroy(root);
            root = copyOf(other.root);
            count = other.count;
        }
        return *this;
    }

    ~NoteTree() { destroy(root); }

    void put(const string& name, const string& content) {
        Node** link = &root;
        while (*link) {
            if (name == (*link)->name) {
                (*link)->content = content;
                return;
            }
            link = (name < (*link)->name) ? &(*link)->left : &(*link)->right;
        }
        *link = new Node{name, content, nullptr, nullptr};
        count++;
    }

    const string* find(const string& name) const {
        Node* n = root;
        while (n) {
            if (name == n->name) return &n->content;
            n = (name < n->name) ? n->left : n->right;
        }
        return nullptr;
    }

    bool remove(const string& name) {
        bool removed = false;
        root = removeFrom(root, name, removed);
        if (removed) count--;
        return removed;
    }

    int size() const { return count; }

    template <typename F>
    void forEach(F visit) const { inorder(root, visit); }

    //whole tree as one string, used for ids and for comparing versions
    string serialize() const {
        string s;
        forEach([&](const string& name, const string& text) {
            s += to_string(name.size()) + ":" + name + to_string(text.size()) + ":" + text;
        });
        return s;
    }
};
