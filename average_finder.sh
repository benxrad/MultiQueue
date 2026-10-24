./one_lock_queue_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000 | grep throughput

./two_lock_queue_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000 | grep throughput
    
./non_blocking_queue_throughput --n_producers 4 --n_consumers 4 --seconds 5 --init_allocator 100000000 | grep throughput
    

for each of these methods, I need to run them with 1,2,4 n_producers and n_consumers. for each method and producer/consumer count, need to do the test 10 times.

the output must show:

 throughput list of 10 attemps with 1 producers and 1 consumers using one_lock:
 throughput list of 10 attemps with 2 producers and 2 consumers using one_lock:
 throughput list of 10 attemps with 4 producers and 4 consumers using one_lock:

 throughput list of 10 attemps with 1 producer and 1 consumer using two_lock:
 throughput list of 10 attemps with 2 producer and 2 consumer using two_lock:
 throughput list of 10 attemps with 4 producer and 4 consumer using two_lock:


 throughput list of 10 attemps with 1 producer and 1 consumer using non_blocing:
 throughput list of 10 attemps with 2 producer and 2 consumer using non_blocing:
 throughput list of 10 attemps with 4 producer and 4 consumer using non_blocing:

please write a bash script to do this.






