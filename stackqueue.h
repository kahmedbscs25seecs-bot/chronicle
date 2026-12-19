//part 3: stack (undo/redo) and queue (BFS), both linked lists
#pragma once

template <typename T>
class Stack {
    struct Node {
        T value;
        Node* next;
    };
    Node* top = nullptr;
    int count = 0;

public:
    ~Stack() { clear(); }

    void push(const T& value) {
        top = new Node{value, top};
        count++;
    }

    //check empty() before calling
    T pop() {
        Node* old = top;
        T value = old->value;
        top = old->next;
        delete old;
        count--;
        return value;
    }

    bool empty() const { return top == nullptr; }
    int size() const { return count; }

    void clear() {
        while (!empty()) pop();
    }
};

template <typename T>
class Queue {
    struct Node {
        T value;
        Node* next;
    };
    Node* head = nullptr;
    Node* tail = nullptr;

public:
    ~Queue() {
        while (!empty()) dequeue();
    }

    void enqueue(const T& value) {
        Node* n = new Node{value, nullptr};
        if (tail) tail->next = n;
        else head = n;
        tail = n;
    }

    //check empty() before calling
    T dequeue() {
        Node* old = head;
        T value = old->value;
        head = old->next;
        if (!head) tail = nullptr;
        delete old;
        return value;
    }

    bool empty() const { return head == nullptr; }
};
