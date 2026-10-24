#!/bin/bash

# Define the queue methods/executables and their corresponding labels
methods=("one_lock_queue_throughput" "two_lock_queue_throughput" "non_blocking_queue_throughput")
labels=("one_lock" "two_lock" "non_blocing")

# Define thread counts to test (1, 2, 4)
counts=(1 2 4)

# Number of attempts per test
ATTEMPTS=3
SECONDS=1
INIT_ALLOC=100000000

for m_idx in "${!methods[@]}"; do
    executable="./${methods[$m_idx]}"
    label="${labels[$m_idx]}"

    for num in "${counts[@]}"; do
        # Determine plural vs singular for output formatting
        prod_str="producers"
        cons_str="consumers"
        if [ "$num" -eq 1 ]; then
            # Adjust singular labels according to specified headers
            if [ "$label" == "one_lock" ]; then
                prod_str="producers"
                cons_str="consumers"
            else
                prod_str="producer"
                cons_str="consumer"
            fi
        fi

        echo " throughput list of $ATTEMPTS attemps with $num $prod_str and $num $cons_str using $label:"

        # Run 10 attempts
        for ((i = 1; i <= ATTEMPTS; i++)); do
            # Run the command and filter for throughput line
            output=$("$executable" --n_producers "$num" --n_consumers "$num" --seconds "$SECONDS" --init_allocator "$INIT_ALLOC" | grep throughput)
            echo "$output"
        done

        echo "" # Blank line between configurations
    done
done
