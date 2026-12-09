printf -v timeus "%016x" ${EPOCHREALTIME/./}
echo "$timeus"
le=$(echo $timeus | tac -rs .. | echo "$(tr -d '\n')")
echo "$le"
cansend vcan0 400#$le
