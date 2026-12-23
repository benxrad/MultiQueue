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

# Performance Benchmarks & Statistics

Throughput benchmarks and concurrency analysis for the five concurrent data structures evaluated in this project.

## Experimental Setup

* **Runs:** Average of **10 runs** per configuration to account for variance.

* **Duration:** 5 seconds per run.

* **Pre-allocation:** $10^8$ nodes pre-allocated via `CustomAllocator` to eliminate OS allocation/deallocation noise.

* **CPU Affinity:** 1 dedicated CPU per producer/consumer thread (e.g., 4 producers + 4 consumers = 8 CPUs).

## 1. Queue Throughput Comparison (4 Producers / 4 Consumers)

With 8 total threads competing on the queue, the **Non-Blocking (Michael-Scott) Queue** achieved the highest throughput, followed by the **Two-Lock Queue**, with the **One-Lock Queue** experiencing the lowest throughput due to single-mutex contention.

| Queue Implementation | Average Throughput (ops/sec) | Relative to One-Lock | 
| ----- | ----- | ----- | 
| **One-Lock Queue** | 3,173,948.60 | 1.00x | 
| **Two-Lock Queue** | 3,354,498.10 | \~1.06x (+5.7%) | 
| **Non-Blocking Queue** | 3,476,554.30 | \~1.10x (+9.5%) | 

```mermaid
xychart-beta
    title "Average Queue Throughput (4P / 4C)"
    x-axis ["One-Lock", "Two-Lock", "Non-Blocking"]
    y-axis "Throughput (Million ops/sec)" 2.8 --> 3.7
    bar [3.17, 3.35, 3.48]
```

### Key Observations

* **One-Lock Queue:** Lowest throughput because all producer and consumer threads contend for a single mutex; only one thread can access the queue at a time.

* **Two-Lock Queue:** Improves concurrency by allowing one enqueue and one dequeue to proceed simultaneously, though contention remains among threads of the same type.

* **Non-Blocking Queue:** Avoids lock overhead entirely; failed `CAS` operations immediately retry instead of blocking threads.

## 2. Queue Scalability Across Thread Configurations

Measuring 10-run averages across **1P/1C (2 threads)**, **2P/2C (4 threads)**, and **4P/4C (8 threads)** shows an overall **negative scalability trend** as contention increases with higher thread counts. *(Values for 1P/1C and 2P/2C are approximated from the report's line graph.)*

| Configuration | One-Lock Queue (ops/sec) | Two-Lock Queue (ops/sec) | Non-Blocking Queue (ops/sec) | 
| ----- | ----- | ----- | ----- | 
| **1P / 1C (2 threads)** | \~4.0M | \~9.8M | \~6.8M | 
| **2P / 2C (4 threads)** | \~4.0M | \~2.1M | \~4.8M | 
| **4P / 4C (8 threads)** | 3.17M | 3.35M | 3.48M | 

```mermaid
xychart-beta
    title "Queue Scalability by Thread Configuration (1-Lock, 2-Lock, Non-Blocking)"
    x-axis ["1P / 1C", "2P / 2C", "4P / 4C"]
    y-axis "Throughput (Million ops/sec)" 0 --> 11
    line [4.0, 4.0, 3.17]
    line [9.8, 2.1, 3.35]
    line [6.8, 4.8, 3.48]
```

> **Legend:** Series 1 = One-Lock Queue | Series 2 = Two-Lock Queue | Series 3 = Non-Blocking Queue

### Scalability Takeaways

* At low contention (**1P/1C**), the **Two-Lock Queue** peaks near **9.8M ops/sec** because the single producer and single consumer never block each other.

* As thread count grows (**2P/2C** and **4P/4C**), contention degrades throughput across all implementations.

* Under the heaviest tested contention (**4P/4C**), the **Non-Blocking Queue** outperforms both lock-based implementations due to the absence of mutex overhead.

## 3. Stack Throughput Comparison (4 Producers / 4 Consumers)

With 8 total threads, the **Lock-Free Stack** dramatically outperformed the **Single-Lock Stack**, delivering nearly **3x** the throughput.

| Stack Implementation | Average Throughput (ops/sec) | Relative to Single-Lock | 
| ----- | ----- | ----- | 
| **Single-Lock Stack** | 2,883,757 | 1.00x | 
| **Lock-Free Stack** | 8,163,235 | \~2.83x (+183.1%) | 

```mermaid
xychart-beta
    title "Average Stack Throughput (4P / 4C)"
    x-axis ["Single-Lock Stack", "Lock-Free Stack"]
    y-axis "Throughput (Million ops/sec)" 0 --> 9
    bar [2.88, 8.16]
```

### Key Observations

* **Single-Lock Stack:** Serializes every `push` and `pop` behind a single mutex guarding the `top` pointer, causing high contention and thread wait times.

* **Lock-Free Stack:** Uses atomic loads, stores, and `CAS` directly on the `top` pointer without locking overhead.

## 4. Correctness & Progress Guarantees Summary

* **Tail-Advancing (`ELabel` / `DLabel` in Non-Blocking Queue):** Because `q_tail` can temporarily lag behind the true last node, both `enqueue` and `dequeue` must help swing `q_tail` forward. Removing either breaks the **lock-free** progress guarantee by allowing threads to loop indefinitely when encountering a lagging tail.

* **ABA Prevention:** Both the Non-Blocking Queue and Lock-Free Stack rely on `CAS` operations, which are vulnerable to the **ABA problem** if a thread is preempted and a memory address is reused. Co-locating a **16-bit version counter/tag** with the pointer inside a 64-bit word resolves this issue by ensuring `CAS` detects structural changes even when the raw address matches.