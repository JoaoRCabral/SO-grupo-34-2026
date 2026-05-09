POLITICA=PRIO
PARALELISMO=1

rm -f log.txt

./controller $PARALELISMO $POLITICA &

sleep 1

./runner -e 1 "sleep 5" &
sleep 0.1
./runner -e 2 "sleep 5" &
sleep 0.1
./runner -e 3 "sleep 5" &
sleep 0.1



./runner -e 1 "sleep 5" &
sleep 0.1
./runner -e 2 "sleep 5" &
sleep 0.1
./runner -e 3 "sleep 5" &
sleep 0.1



./runner -e 4 "ls" &
sleep 0.1
./runner -e 5 "sleep 1" &
sleep 0.1
./runner -e 4 "echo olá" &
sleep 0.1

./runner -c &

./runner -s

wait