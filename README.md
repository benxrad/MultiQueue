# Concurrent Queues and Stacks

This project implements and evaluates five thread-safe concurrent data structures in C++, three queues and two stacks, comparing **coarse-grained locking**, **fine-grained locking**, and **lock-free (non-blocking)** synchronization strategies. It is based on the algorithms presented in Maged M. Michael and Michael L. Scott's paper, *Simple, Fast, and Practical Non-Blocking and Blocking Concurrent Queue Algorithms*.

## Overview & Goals

The primary objective of this project is to build, verify, and benchmark high-performance concurrent data structures while addressing low-level parallel programming challenges such as:
* **Data Layout & False Sharing:** Designing memory layouts that minimize cache contention between concurrent threads.
* **Memory Allocation Overhead:** Utilizing a custom, thread-safe pre-allocating memory allocator (`CustomAllocator`) so throughput benchmarks measure synchronization overhead rather than OS allocation latency.
* **Lock-Free Synchronization:** Using Compare-And-Swap (`CAS`), tagged pointers (packing a 16-bit counter into the upper bits of a 64-bit pointer alongside the 48-bit virtual address to prevent the ABA problem), and explicit memory fences (`LFENCE` / `SFENCE`) to guarantee correct ordering without locks.

## Implemented Data Structures

### Queues (`queues/`)
1. **`OneLockQueue` (`one_lock_queue.h`):** Uses coarse-grained synchronization with a single lock protecting all `enqueue` and `dequeue` operations.
2. **`TwoLockQueue` (`two_lock_queue.h`):** Uses fine-grained synchronization with separate locks for the head (`dequeue`) and tail (`enqueue`), allowing one producer and one consumer to operate concurrently.
3. **`NonBlockingQueue` (`non_blocking_queue.h`):** Implements the lock-free Michael-Scott queue using `CAS`, memory fences, and tagged pointers (`pointer_t`) to coordinate concurrent producers and consumers without blocking.

### Stacks (`stacks/`)
4. **`OneLockStack` (`one_lock_stack.h`):** An unbounded, linked-list-based stack using a single lock to synchronize all `push` and `pop` operations.
5. **`LockFreeStack` (`lock_free_stack.h`):** An unbounded, lock-free stack where `push` and `pop` operations update the top pointer directly via a single successful `CAS` operation.

## Project Structure

* `queues/` – Header implementations for `OneLockQueue`, `TwoLockQueue`, and `NonBlockingQueue`.
* `stacks/` – Header implementations for `OneLockStack` and `LockFreeStack`.
* `common/` – Shared utilities, including the `CAS()` helper and `CustomAllocator`.
* `lib/` – Supporting project libraries.
* `driver_correctness.cpp` – Validation suite where producer and consumer threads insert and remove elements from an input file and verify correctness.
* `driver_throughput.cpp` – Benchmark suite that measures the total operations performed over a fixed duration across varying thread counts.
* `Makefile` – Build targets for compiling correctness and throughput binaries for each data structure.

## Building & Running

### 1. Correctness Testing
Verify that a data structure properly enqueues/pushes and dequeues/pops elements without data loss or corruption:

```bash
make one_lock_queue_correctness
./one_lock_queue_correctness --n_producers 2 --n_consumers 2 --input_file <path_to_input> --init_allocator <size>
```

**Arguments:**
* `--n_producers`: Number of producer threads.
* `--n_consumers`: Number of consumer threads.
* `--input_file`: Path to the file containing input values.
* `--init_allocator`: Initial number of nodes to pre-allocate in `CustomAllocator`.

### 2. Throughput Benchmarking
Measure the operational throughput of a data structure over a specified number of seconds:

```bash
make non_blocking_queue_throughput
./non_blocking_queue_throughput --n_producers 2 --n_consumers 2 --seconds 5 --init_allocator 10
```

**Arguments:**
* `--n_producers`: Number of producer threads.
* `--n_consumers`: Number of consumer threads.
* `--seconds`: Duration to run the benchmark.
* `--init_allocator`: Initial number of nodes to pre-allocate in `CustomAllocator`.

### 3. Generating Test Inputs
You can generate custom datasets for correctness testing using the included generator:

```bash
./generate_test_input --nValues 1000 --outputFile "rand_1000"
```

### 4. Cleaning Up
Remove compiled binaries and temporary object files:

```bash
make clean
```