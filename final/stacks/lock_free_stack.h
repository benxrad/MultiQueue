#include "../common/allocator.h"
#include <atomic>
#include <thread>
#include <chrono>
#include <stdexcept>
#include <iostream>
#include <new>

template <class T>
class Node
{
public:
        T value;
        Node<T>* next;
        Node<T>* retired_next;
        //default values, next is set to nullptr on default
        Node(T val) : value(val), next(nullptr), retired_next(nullptr) {}
};

template <class T>
class LockFreeStack
{
    // atomic top to be used concurrently

    std::atomic<Node<T>*> top{nullptr}; //top
    std::atomic<Node<T>*> retired{nullptr};

    CustomAllocator my_allocator_;

    void takeout(Node<T>* node) {
        Node<T>* oldRetired = retired.load();
        do {
            node->retired_next = oldRetired;
        } while (!retired.compare_exchange_weak(oldRetired, node));
    }

    void backoff() {
        // use a simple backoff for c++ 
        //10 microsecond delay before trying again
        // std::this_thread access the current thrad being executed
        std::this_thread::sleep_for(std::chrono::microseconds(10));
    }
    

public:
    LockFreeStack() : my_allocator_()
    {
        std::cout << "Using LockFreeStack\n";
    }

    void initStack(long t_my_allocator_size)
    {
        std::cout << "Using Allocator\n";
        my_allocator_.initialize(t_my_allocator_size, sizeof(Node<T>));
        // Perform any necessary initializations
        top.store(nullptr);
        retired.store(nullptr);
    }

    bool tryPush(Node<T>* node) {
        Node<T>* oldTop = top.load();

        node->next = oldTop;

        // CASchange top only if itstill equals oldTop
        return top.compare_exchange_strong(oldTop, node);
    }

    /**--------------------
     * basically create a reate a new node with value and update it to be the top of the stack.
     */
    void push(T value)
    {
        void* storage = my_allocator_.newNode();
        Node<T>* node;
        try {
            node = new (storage) Node<T>(value);
        } catch (...) {
            my_allocator_.freeNode(storage);
            throw;
        }

        while (true) {
            if (tryPush(node)) {
                return;
            }

            backoff();
        }
    }

    Node<T>* tryPop() {
        while (true) {
            Node<T>* oldTop = top.load();

            if (oldTop == nullptr) {
                return nullptr;
            }

            Node<T>* newTop = oldTop->next;

        // CAS: remove top only if it hasn't changed
            if (top.compare_exchange_strong(oldTop, newTop)) {
                return oldTop;
            }
            backoff();
        }
    }

    /**
     * If the stack isempty: return false!!!
     * else,copy the value at the top of the stack into vlaue,,, update
     * the top to point to the next element in the stack, return true.
     */
    bool pop(T *value)
    {
        Node<T>* node = tryPop();
        if (node == nullptr)
            return false;
        try {
            *value = node->value;
        } catch (...) {
            takeout(node);
            throw;
        }
        // Keep next and the node alive for other threads' outstanding reads.
        takeout(node);
        return true;
    }

    void cleanup()
    {
        // threads must have finished before cleanup.
        Node<T>* node = top.exchange(nullptr);
        while (node != nullptr) {
            Node<T>* next = node->next;
           
            my_allocator_.freeNode(node);
            node = next;
        }
        node = retired.exchange(nullptr);
        while (node != nullptr) {
            Node<T>* next = node->retired_next;
            
            my_allocator_.freeNode(node);
            node = next;
        }
        my_allocator_.cleanup();
    }
};
