
# compile and run an instance of the One-Lock_queue:

make two_lock_queue_correctness
echo correctness
./two_lock_queue_correctness --n_producers 2 --n_consumers 2 --input_file /scratch/assignment3/inputs/rand_10M
echo throughput

make two_lock_queue_throughput
./two_lock_queue_throughput --n_producers 2 --n_consumers 2 --seconds 5 --init_allocator 100000000