
# compile and run an instance of the One-Lock_queue:

make one_lock_stack_correctness
./one_lock_stack_correctness --n_producers 4 --n_consumers 4 --input_file /scratch/assignment3/inputs/rand_10M



echo ------------
make one_lock_stack_throughput
./one_lock_stack_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000