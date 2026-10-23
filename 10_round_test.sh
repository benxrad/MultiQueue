
# one-lock throughouts for 10 rounds
echo ----------------------
echo ONE-LOCK
for i in {1..10}; do
        echo "$i."
    ./one_lock_queue_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000 | grep throughput

done

echo -----------------------
echo TWO-LOCK
for i in {1..10}; do
    echo "$i."
    ./two_lock_queue_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000 | grep throughput
    
done

echo -----------------------
echo NON-BLOCKING
for i in {1..10}; do
    echo "$i."
    ./non_blocking_queue_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000 | grep throughput
    
done


