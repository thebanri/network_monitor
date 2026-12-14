set terminal pngcairo size 900,600
set output "ber.png"

set datafile separator ","
set logscale y
set format y "10^{%L}"
set grid
set xlabel "SNR (dB)"
set ylabel "BER"

plot "ber.csv" skip 1 using 1:2 with linespoints title "NRZ-L", \
     "ber.csv" skip 1 using 1:3 with linespoints title "NRZI", \
     "ber.csv" skip 1 using 1:4 with linespoints title "Manchester"
