//part 1: hashing and the hash table
#pragma once
#include <string>
#include <cstdint>
using namespace std;

//FNV-1a, gives an 8 character hex id
string fnv1a(const string& data) {
    uint32_t hash = 2166136261u;
    for (unsigned char c : data) {
        hash ^= c;
        hash *= 16777619u;
    }

    const char* hex = "0123456789abcdef";
    string out(8, '0');
    for (int i = 7; i >= 0; i--) {
        out[i] = hex[hash & 15];
        hash >>= 4;
    }
    return out;
}

//string key -> value, collisions go into a linked list (chaining)
template <typename V>
class HashTable {
    struct Entry {
        string key;
        V value;
        Entry* next;
    };

    Entry** buckets;
    int capacity;
    int count = 0;

    int indexOf(const string& key) const {
        uint32_t h = 2166136261u;
        for (unsigned char c : key) { h ^= c; h *= 16777619u; }
        return h % capacity;
    }

    void rehash() {
        int oldCapacity = capacity;
        Entry** old = buckets;
        capacity *= 2;
        buckets = new Entry*[capacity]();

        for (int i = 0; i < oldCapacity; i++) {
            Entry* e = old[i];
            while (e) {
                Entry* next = e->next;
                int idx = indexOf(e->key);
                e->next = buckets[idx];
                buckets[idx] = e;
                e = next;
            }
        }
        delete[] old;
    }

public:
    HashTable(int cap = 8) : buckets(new Entry*[cap]()), capacity(cap) {}

    ~HashTable() {
        for (int i = 0; i < capacity; i++) {
            Entry* e = buckets[i];
            while (e) {
                Entry* next = e->next;
                delete e;
                e = next;
            }
        }
        delete[] buckets;
    }

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    //insert, or update if the key is already there
    void put(const string& key, const V& value) {
        int idx = indexOf(key);
        for (Entry* e = buckets[idx]; e; e = e->next) {
            if (e->key == key) { e->value = value; return; }
        }
        buckets[idx] = new Entry{key, value, buckets[idx]};
        count++;

        if (count * 4 > capacity * 3) rehash();   //keep load under 75%
    }

    V* get(const string& key) {
        for (Entry* e = buckets[indexOf(key)]; e; e = e->next)
            if (e->key == key) return &e->value;
        return nullptr;
    }

    bool contains(const string& key) { return get(key) != nullptr; }

    bool remove(const string& key) {
        Entry** link = &buckets[indexOf(key)];
        while (*link) {
            if ((*link)->key == key) {
                Entry* dead = *link;
                *link = dead->next;
                delete dead;
                count--;
                return true;
            }
            link = &(*link)->next;
        }
        return false;
    }

    int size() const { return count; }

    template <typename F>
    void forEach(F visit) {
        for (int i = 0; i < capacity; i++)
            for (Entry* e = buckets[i]; e; e = e->next)
                visit(e->key, e->value);
    }
};
