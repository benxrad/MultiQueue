
# compile and run an instance of the One-Lock_queue:

make one_lock_queue_correctness
./one_lock_queue_correctness --n_producers 2 --n_consumers 2 --input_file /scratch/assignment3/inputs/rand_10M


echo
echo
echo ------------
make one_lock_queue_throughput
./one_lock_queue_throughput --n_producers 2 --n_consumers 2 --seconds 5 --init_allocator 100000000