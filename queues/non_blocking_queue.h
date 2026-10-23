#include "../common/allocator.h"
#include "../common/utils.h"
#include <iostream>
#include <thread>
#include <functional>
#include <new>
#include <atomic>
#include <mutex>
#include <cstdint>

#define LFENCE asm volatile("lfence" : : : "memory")
#define SFENCE asm volatile("sfence" : : : "memory")

// for n=4, it returns [0000...0001111], length=64
uint64_t rightmask(int n)
{
    if (n <= 0)
        return 0;
    if (n >= 64)
        return UINT64_MAX;
    return (uint64_t{1} << n) - 1;
}

// this struct holds a combination pointer, *ptr={ count | address }
template <class P>
struct pointer_t
{
    P *ptr;

    P *address() const
    {
        uint64_t bits = reinterpret_cast<uint64_t>(ptr);
        return reinterpret_cast<P *>(bits & rightmask(48));
    }

    uint16_t count() const
    {
        uint64_t bits = reinterpret_cast<uint64_t>(ptr);
        return static_cast<uint16_t>((bits >> 48) & rightmask(16));
    }
};

// returns a pointer_t<P> based on the Node<T>*
template <class P>
pointer_t<P> make_pointer(P *address, uint16_t count)
{
    // do a quick check if we are passing a uint64_t valid address to Node<T>*
    static_assert(sizeof(P *) == sizeof(uint64_t), "64-bit pointers required");
    const uint64_t bits = (reinterpret_cast<uint64_t>(address) & rightmask(48)) | (static_cast<uint64_t>(count) << 48);
    return pointer_t<P>{reinterpret_cast<P *>(bits)};
}

template <class T>
class Node
{
public:
    T value;
    pointer_t<Node<T>> next;
};

template <class T>
class NonBlockingQueue
{
    pointer_t<Node<T>> qhead;
    pointer_t<Node<T>> qtail;

    CustomAllocator my_allocator_;

public:
    NonBlockingQueue() : my_allocator_()
    {
        std::cout << "Using NonBlockingQueue\n";
    }

    void initQueue(long t_my_allocator_size)
    {
        // Node<T>* newNode = (Node<T>*)my_allocator_.newNode();
        // my_allocator_.freeNode(newNode);
        std::cout << "Using Allocator\n";
        my_allocator_.initialize(t_my_allocator_size, sizeof(Node<T>));
        Node<T> *dummy = (Node<T> *)my_allocator_.newNode();
        dummy->next.ptr = null; // set dummy->next.ptr to null
        // set qhead and qtail to dummy node
        qhead = make_pointer((Node<T> *)dummy, 0);
        qtail = qhead;
    }

    void enqueue(T value)
    {
        // Use LFENCE and SFENCE as mentioned in pseudocode
        // enqueue a node using CAS, unbounded, no need to check size
        // 1. check if the tail is still consistent with the snapshot
        // 2. check if the tail is the actual tail, if yes connect node and break |
        // 3. if not swing it forward.
        // 3. try to connect the node.

        // prepare the node to be enqueued
        Node<T> *node = (Node<T> *)my_allocator_.newNode();
        node->value = value;
        node->next.ptr = nullptr;
        SFENCE;

        pointer_t<Node<T>> tail;
        pointer_t<Node<T>> tailNext;

        while (true)
        {

            // tail = q_tail
            // LFENCE;
            // next = tail.address()->next

            tail = qtail; // tail is a snapshot of qtail
            LFENCE;
            tailNext = tail.address()->next; // tailNext points to the next

            LFENCE;
            if (tail == qtail)
            {
                // tail is still equal to qtail, we can proceed
                if (tailNext.ptr == null)
                { // whenever .ptr == null, null
                    // tailNext is null so tail is at the end of queue
                    //  we can proceed with connecting the node
                    // connect tail->next to *node
                    if (CAS(&tail.address()->next, tailNext, make_pointer(node, tailNext.count() + 1)))
                        break;
                }
                else
                {
                    // tail->next is not null --> try swinging the qtail forward
                    // CAS(&q_tail, tail, <next.address(), tail.count()+1>)
                    CAS(&q_tail, tail, make_pointer(tailNext.address(), tail.count() + 1));
                }
            }
        }
        SFENCE;
    }

    bool dequeue(T *value)
    {

        head = q_head
            LFENCE;
        tail = q_tail
            LFENCE;
        next = head.address()->next
            LFENCE;

        pointer_t<Node<T>> head;
        pointer_t<Node<T>> tail;
        pointer_t<Node<T>> nextHead;

        while (true)
        {
            head = qhead;
            LFENCE;
            tail = qtail;
            LFENCE;
            next = head.address()->next;

            if (head == qhead)
            {
                if (head.address() == tail.address())
                {
                    // queue is empty and we can't dequeue
                    if (nextHead.ptr == nullptr)
                    {
                        // head and tail are equal and tail->next is null
                        return false;
                    }
                    else
                    {
                        // tail->next is not null, swing tail forward
                        CAS(&q_tail, tail, make_pointer(nextHead.address(), tail.count() + 1));
                    }
                }
                else
                {
                    // head != tail
                    //  then we'd just need to move qhead to nextHead
                    *value = nextHead.address()->value;
                    CAS(&q_head, head, make_pointer(nextHead.address(), head.count() + 1));
                }
            }
        }
        // clean the removed node "head"
        my_allocator.freeNode(head.address());
        return true;
    }

    void cleanup()
    {
        my_allocator_.cleanup();
    }
};
