#include "../common/allocator.h"
#include <iostream>
#include <thread>
#include <functional>
#include <new>
#include <atomic>
#include <mutex>

template <class T>
class Node
{
    public:
    T value;
    Node<T>* next;
};

template <class T>
class OneLockQueue
{
    CustomAllocator my_allocator_;
    std::mutex sharedLock;
    long capacity = 0;
    long size = 0;
    Node<T>* head = nullptr;
    Node<T>* tail = nullptr;
public:
    OneLockQueue() : my_allocator_()
    {
        std::cout << "Using OneLockQueue\n";
    }
    //what we need
    // we need a shared lock

    

    //----------------------
    void initQueue(long t_my_allocator_size){
        std::cout << "Using Allocator\n";
        my_allocator_.initialize(t_my_allocator_size, sizeof(Node<T>));
        // Initialize the queue head or tail here
        // head and tail point to dummy node:
        Node<T>* dummy = (Node<T>*)my_allocator_.newNode();
        dummy->next = nullptr;
        head = dummy;
        tail=dummy;
        capacity = t_my_allocator_size;
        size = 0;

        //Node<T>* newNode = (Node<T>*)my_allocator_.newNode();
        //my_allocator_.freeNode(newNode);
    }

    void enqueue(T value)
    {
        //create a node
        Node<T>* node = (Node<T>*)my_allocator_.newNode();
        node->value = value;
        node->next = nullptr;
        //lock the tail and add it to tail
        sharedLock.lock();
            Node<T>* oldTail = tail;
            oldTail->next = node;
            tail = node;
            size++;
        sharedLock.unlock();

    }

    bool dequeue(T *value)
    {
        std::lock_guard<std::mutex> lock(sharedLock);
        Node<T>* oldHead = head;
        Node<T>* newHead = head->next;
        
        if(newHead == nullptr){
            return false;
        }
        *value = newHead->value;
        head = newHead;
        --size;
        my_allocator_.freeNode(oldHead);
        return true;
    }

    void cleanup()
    {
        my_allocator_.cleanup();
    }
};
