#include "../common/allocator.h"
#include "../common/utils.h"
#include <iostream>
#include <thread>
#include <functional>
#include <new>
#include <atomic>
#include <mutex>
#include <cstdint>

template <class T>
class Node
{
public:
    	T value;
	Node<T>* next;
};

template <class T>
class OneLockStack
{
    Node<T>* top = nullptr; // top pointer
	std::mutex sharedLock; // shared lock
    
    CustomAllocator my_allocator_;
public:
    OneLockStack() : my_allocator_()
    {
        std::cout << "Using OneLockStack\n";
    }

    void initStack(long t_my_allocator_size)
    {
        std::cout << "Using Allocator\n";
        my_allocator_.initialize(t_my_allocator_size, sizeof(Node<T>));
        // Initialize before starting worker threads.
        top = nullptr;
    }

    /**
     * Create a new node with value `value` and update it to be the top of the stack.
     * This operation must always succeed.
     */
    void push(T value)
    {
        std::lock_guard<std::mutex> lock(sharedLock);
        void* storage = my_allocator_.newNode();
        try
        {
            top = new (storage) Node<T>{value, top};
        }
        catch (...)
        {
            my_allocator_.freeNode(storage);
            throw;
        }
    }

    /**
     * If the stack is empty: return false.
     * Otherwise: copy the value at the top of the stack into `value`, update
     * the top to point to the next element in the stack, and return true.
     */
    bool pop(T *value)
    {
        std::lock_guard<std::mutex> lock(sharedLock);
        if (top == nullptr)
            return false;

        Node<T>* node = top;
        *value = node->value;
        top = node->next;
        my_allocator_.freeNode(node);
        return true;
    }

    void cleanup()
    {
        // Call after all worker threads have finished.

        my_allocator_.cleanup();
    }
};
