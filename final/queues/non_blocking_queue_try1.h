#ifndef NON_BLOCKING_QUEUE_TRY1_H
#define NON_BLOCKING_QUEUE_TRY1_H

#include "../common/allocator.h"
#include "../common/utils.h"
#include <iostream>
#include <thread>
#include <functional>
#include <new>
#include <atomic>
#include <mutex>
#include <cstdint>

#if defined(__x86_64__)
#define LFENCE asm volatile("lfence" : : : "memory")
#define SFENCE asm volatile("sfence" : : : "memory")
#elif defined(__aarch64__) || defined(__arm64__)
#define LFENCE asm volatile("dmb ishld" : : : "memory")
#define SFENCE asm volatile("dmb ishst" : : : "memory")
#else
#error "This queue requires a supported 64-bit architecture"
#endif

inline uint64_t rightmask(int n)
{
    if (n <= 0) return 0;
    if (n >= 64) return UINT64_MAX;
    return (uint64_t{1} << n) - 1;
}


template <class P>
struct pointer_t
{
    P *ptr;

    P * address() const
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

template <class P>
pointer_t<P> make_pointer(P* address, uint16_t count)
{
    static_assert(sizeof(P*) == sizeof(uint64_t), "64-bit pointers required");
    const uint64_t bits = (reinterpret_cast<uint64_t>(address) & rightmask(48))
                        | (static_cast<uint64_t>(count) << 48);
    return pointer_t<P>{reinterpret_cast<P*>(bits)};
}


template <class T>
class Node
{
public:
    T value;
    std::atomic<pointer_t<Node<T>>> next;

    Node() : value(), next(pointer_t<Node<T>>{nullptr}) {}
    explicit Node(T item) : value(item), next(pointer_t<Node<T>>{nullptr}) {}
};

template <class T>
class NonBlockingQueue
{
    using TaggedPointer = pointer_t<Node<T>>;
    std::atomic<TaggedPointer> q_head{TaggedPointer{nullptr}};
    std::atomic<TaggedPointer> q_tail{TaggedPointer{nullptr}};
    CustomAllocator my_allocator_;

public:
    NonBlockingQueue() : my_allocator_()
    {
        std::cout << "Using NonBlockingQueue\n";
    }

    void initQueue(long t_my_allocator_size)
    {
        std::cout << "Using Allocator\n";
        my_allocator_.initialize(t_my_allocator_size, sizeof(Node<T>));
        // Initialization and cleanup must run without concurrent operations.
        Node<T>* node = new (my_allocator_.newNode()) Node<T>();
        q_head.store(make_pointer(node, 0));
        q_tail.store(make_pointer(node, 0));
    }

    void enqueue(T value)
    {
        Node<T>* node = new (my_allocator_.newNode()) Node<T>(value);
        SFENCE;
        TaggedPointer tail;
        while (true)
        {
            tail = q_tail.load();
            LFENCE;
            TaggedPointer next = tail.address()->next.load();
            LFENCE;
            if (tail.ptr == q_tail.load().ptr)
            {
                if (next.address() == nullptr)
                {
                    TaggedPointer expected = next;
                    if (tail.address()->next.compare_exchange_strong(
                            expected, make_pointer(node, next.count() + 1)))
                        break;
                }
                else
                {
                    TaggedPointer expected = tail;
                    q_tail.compare_exchange_strong(
                        expected, make_pointer(next.address(), tail.count() + 1));
                }
            }
        }
        SFENCE;
        TaggedPointer expected = tail;
        q_tail.compare_exchange_strong(
            expected, make_pointer(node, tail.count() + 1));
    }

    bool dequeue(T *value)
    {
        TaggedPointer head;
        while (true)
        {
            head = q_head.load();
            LFENCE;
            TaggedPointer tail = q_tail.load();
            LFENCE;
            TaggedPointer next = head.address()->next.load();
            LFENCE;
            if (head.ptr == q_head.load().ptr)
            {
                if (head.address() == tail.address())
                {
                    if (next.address() == nullptr)
                        return false;
                    TaggedPointer expected = tail;
                    q_tail.compare_exchange_strong(
                        expected, make_pointer(next.address(), tail.count() + 1));
                }
                else
                {
                    *value = next.address()->value;
                    TaggedPointer expected = head;
                    if (q_head.compare_exchange_strong(
                            expected, make_pointer(next.address(), head.count() + 1)))
                        break;
                }
            }
        }
        // As in the supplied algorithm, this requires a thread-safe allocator
        // with a reclamation/reuse policy safe for outstanding node readers.
        my_allocator_.freeNode(head.address());
        return true;
    }

    void cleanup()
    {
        my_allocator_.cleanup();
    }
};

#endif
