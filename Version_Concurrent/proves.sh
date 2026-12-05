#!/bin/bash
# Mesura el temps real (segons) de cada configuració, 3 repeticions.
TIMEFORMAT=%R
FITXER=Ciudades/tsp50.txt
SORTIDA=resultats.txt
> $SORTIDA

# Versió seqüencial (ajusta la ruta on tinguis AntTspSec)
for rep in 1 2 3; do
    s=$( { time ./AntTspSec -c $FITXER -h 1000 -i 10000 > /dev/null; } 2>&1 )
    echo "seq 0 $rep $s" >> $SORTIDA
done

# Versió concurrent amb diferents fils
for t in 1 2 4 8; do
    for rep in 1 2 3; do
        s=$( { time ./AntTspCon -c $FITXER -h 1000 -i 10000 -t $t > /dev/null; } 2>&1 )
        echo "con $t $rep $s" >> $SORTIDA
    done
done