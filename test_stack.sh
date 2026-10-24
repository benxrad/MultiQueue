
echo ------------ 1 lock stack corr

./one_lock_stack_correctness --n_producers 4 --n_consumers 4 --input_file /scratch/assignment3/inputs/rand_10M



echo ------------ 1 lock stack throu

./one_lock_stack_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000



echo ------------ free lock stack corr

./lock_free_stack_correctness --n_producers 4 --n_consumers 4 --input_file /scratch/assignment3/inputs/rand_10M



echo ------------ free lock stack throu
make one_lock_stack_throughput
./lock_free_stack_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000