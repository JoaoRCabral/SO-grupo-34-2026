POLITICA=PRIO
PARALELISMO=1

rm -f log.txt

./controller $PARALELISMO $POLITICA &

sleep 1

./runner -e 100 "sleep 5" &
./runner -e 100 "sleep 5" &
./runner -e 100 "sleep 5" &
./runner -e 100 "sleep 5" &

sleep 1 

./runner -e 1 "ls -l" &

sleep 1

./runner -s

wait
