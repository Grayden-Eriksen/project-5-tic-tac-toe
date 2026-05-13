#!/bin/bash
while true
do
    ROW=$(( RANDOM % 3 ))
    COL=$(( RANDOM % 3 ))
    mosquitto_pub -t "tictactoe/random" -m "X${ROW}${COL}"
    sleep 3
done