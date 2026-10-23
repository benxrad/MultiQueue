
echo correctness
make two_lock_queue_correctness
./two_lock_queue_correctness --n_producers 4 --n_consumers 4 --input_file /scratch/assignment3/inputs/rand_10M

echo throughput
make two_lock_queue_throughput
./two_lock_queue_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000