COMANDOS_TOTAIS=10
POLITICA=FIFO

for N in 1 2 5; do
    
    ./controller $N $POLITICA &
    sleep 1
    
    for i in $(seq 1 $COMANDOS_TOTAIS); do
        ./runner -e $i "sleep 2" &
    done
    
    sleep 1
    ./runner -s

    wait
done

