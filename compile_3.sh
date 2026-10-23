
# compile and run an instance of the One-Lock_queue:

make non_blocking_queue_correctness
echo correctness
./non_blocking_queue_correctness --n_producers 4 --n_consumers 4 --input_file /scratch/assignment3/inputs/rand_10M

echo throughput
make non_blocking_queue_throughput
./non_blocking_queue_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000