# Dades per a l'informe - Practica 2 (ACO/TSP concurrent)

Generat: 2026-12-14 12:55:54

## 1. Entorn de proves (hardware/software)

- CPU: 12th Gen Intel(R) Core(TM) i7-12650H
- Nuclis fisics: 10
- Fils logics (threads HW): 16
- RAM: 15.71 GB
- SO: Microsoft Windows 11 Pro (10.0.26300, 64 bits)
- Compilador: gcc (via WSL/Linux, `gcc` + `make`)
- Compilacio: `make clean && make` (flags del projecte: `-O3 -Wall -pedantic -pthread` a la versio concurrent; `-O3 -pg -Wall -pedantic` a la sequencial)

Comandes usades per obtenir el HW (PowerShell):
```powershell
Get-CimInstance Win32_Processor | Select-Object Name,NumberOfCores,NumberOfLogicalProcessors
Get-CimInstance Win32_ComputerSystem | Select-Object @{N='RAM_GB';E={[math]::Round($_.TotalPhysicalMemory/1GB,2)}}
Get-CimInstance Win32_OperatingSystem | Select-Object Caption,Version,OSArchitecture
```

## 2. Metodologia

- Fitxers grans provats: `tsp40.txt`, `tsp50.txt`.
- Parametres fixos (iguals a seq i con): `-h 200 -i 2000`.
- Fils provats (concurrent): `1, 2, 4, 8, 16`.
- Repeticions: 3 per configuracio.
- Metrica principal per comparar: **temps de paret (wall-clock)** mesurat externament amb `time.monotonic()` (Python) envoltant l'execucio.
- Metrica secundaria (la que imprimeix el programa): "Tiempo requerido..." (la sequencial usa `clock()` CPU-time; la concurrent usa `clock_gettime(CLOCK_MONOTONIC)`). Per coherencia, el speedup de l'informe s'ha calculat amb **temps de paret**.
- Execucions fetes des de WSL (Linux) sobre els binaris compilats al mateix entorn.

Comandes d'execucio (exemple):
```bash
# Sequencial
cd Version_Secuencial/AntTSP
./AntTspSec -c ./Ciudades/tsp40.txt -h 200 -i 2000

# Concurrent
cd Version_Concurrent
./AntTspCon -c Ciudades/tsp40.txt -h 200 -i 2000 -t 4
```

## 3. Resultats (mitjanes de 3 execucions)

### tsp40.txt

| Versio | Fils | Repeticions | Temps programa mitja (s) | Desv. (s) | Temps paret mitja (s) | Speedup vs seq (paret) | Eficiencia vs seq |
|---|---:|---:|---:|---:|---:|---:|---:|
| Sequencial | - | 3 | 4.0942 | 0.0314 | 4.1460 | 1.0000 | 1.0000 |
| Concurrent | 1 | 3 | 3.9934 | 0.0227 | 4.0345 | 1.0276 | 1.0276 |
| Concurrent | 2 | 3 | 2.1664 | 0.0076 | 2.2000 | 1.8845 | 0.9423 |
| Concurrent | 4 | 3 | 1.6099 | 0.0114 | 1.6265 | 2.5491 | 0.6373 |
| Concurrent | 8 | 3 | 1.9527 | 0.0409 | 1.9765 | 2.0976 | 0.2622 |
| Concurrent | 16 | 3 | 2.3571 | 0.0073 | 2.3889 | 1.7355 | 0.1085 |

Taula speedup (referencia: sequencial, temps paret) ? tsp40.txt

| Fils | Temps paret mitja (s) | Speedup (Tseq/Tp) | Eficiencia (Speedup/p) |
|---:|---:|---:|---:|
| 1 | 4.0345 | 1.0276 | 1.0276 |
| 2 | 2.2000 | 1.8845 | 0.9423 |
| 4 | 1.6265 | 2.5491 | 0.6373 |
| 8 | 1.9765 | 2.0976 | 0.2622 |
| 16 | 2.3889 | 1.7355 | 0.1085 |

### tsp50.txt

| Versio | Fils | Repeticions | Temps programa mitja (s) | Desv. (s) | Temps paret mitja (s) | Speedup vs seq (paret) | Eficiencia vs seq |
|---|---:|---:|---:|---:|---:|---:|---:|
| Sequencial | - | 3 | 6.3153 | 0.0146 | 6.3522 | 1.0000 | 1.0000 |
| Concurrent | 1 | 3 | 6.2201 | 0.0136 | 6.2401 | 1.0180 | 1.0180 |
| Concurrent | 2 | 3 | 3.4772 | 0.0187 | 3.5096 | 1.8100 | 0.9050 |
| Concurrent | 4 | 3 | 2.2816 | 0.0320 | 2.3167 | 2.7419 | 0.6855 |
| Concurrent | 8 | 3 | 2.5580 | 0.0526 | 2.5832 | 2.4591 | 0.3074 |
| Concurrent | 16 | 3 | 2.7543 | 0.0066 | 2.7890 | 2.2776 | 0.1423 |

Taula speedup (referencia: sequencial, temps paret) ? tsp50.txt

| Fils | Temps paret mitja (s) | Speedup (Tseq/Tp) | Eficiencia (Speedup/p) |
|---:|---:|---:|---:|
| 1 | 6.2401 | 1.0180 | 1.0180 |
| 2 | 3.5096 | 1.8100 | 0.9050 |
| 4 | 2.3167 | 2.7419 | 0.6855 |
| 8 | 2.5832 | 2.4591 | 0.3074 |
| 16 | 2.7890 | 2.2776 | 0.1423 |


## 4. Observacions per a la discussio

- La versio concurrent amb `t=1` te un temps molt similar al sequencial (lleuger overhead de sincronitzacio/threads), com s'esperava.
- El millor temps observat en aquestes proves es dona a **4 fils** (tsp40: speedup ~2.55x, tsp50: ~2.74x respecte seq, temps de paret).
- A partir de 8 i 16 fils el temps **empitjora** respecte a 4 fils: la barrera sincronitza cada iteracio, el diposit de feromones esta protegit per un mutex global (`mutex_feromones`) i l'evaporacio la fa un sol fil (fil 0) mentre els altres esperen. Aixo limita l'escalabilitat (Llei d'Amdahl / overhead de sincronitzacio).
- `tsp50` escala lleugerament millor que `tsp40` perque hi ha mes treball per formiga (mes ciutats), cosa que amortitza millor el cost de sincronitzacio.
- Nota: les execucions s'han fet amb `-h 200 -i 2000` per obtenir mesures repetibles en temps raonable; per a la comparativa "oficial" de l'enunciat (40/50 ciutats) convindria repetir amb els parametres finals que vulgueu entregar (p. ex. `-h 1000 -i 10000`) i actualitzar les taules.
- IMPORTANT: el codi concurrent actual de `Tsp.c` ja fa servir `rand_r(seed)` a `random_double`; si es compara amb un binari antic compilat abans d'aquest canvi, cal recompilar.

## 5. Dades en brut (per tra?abilitat)

Fitxers:
- `mesures/bench_raw.csv` (totes les execucions)
- `mesures/bench_summary.csv` (resum + speedup/eficiencia)
- `mesures/bench_progress.log` (log d'execucio)

| Tipus | Fitxer | Fils | Rep | Temps programa (s) | Temps paret (s) |
|---|---|---:|---:|---:|---:|
| seq | tsp40.txt | 0 | 1 | 4.137565 | 4.1836 |
| seq | tsp40.txt | 0 | 2 | 4.063979 | 4.1137 |
| seq | tsp40.txt | 0 | 3 | 4.081083 | 4.1407 |
| con | tsp40.txt | 1 | 1 | 3.983748 | 4.0370 |
| con | tsp40.txt | 1 | 2 | 3.971755 | 4.0052 |
| con | tsp40.txt | 1 | 3 | 4.024740 | 4.0613 |
| con | tsp40.txt | 2 | 1 | 2.160010 | 2.1902 |
| con | tsp40.txt | 2 | 2 | 2.177086 | 2.2152 |
| con | tsp40.txt | 2 | 3 | 2.162097 | 2.1946 |
| con | tsp40.txt | 4 | 1 | 1.593852 | 1.6090 |
| con | tsp40.txt | 4 | 2 | 1.616109 | 1.6325 |
| con | tsp40.txt | 4 | 3 | 1.619698 | 1.6379 |
| con | tsp40.txt | 8 | 1 | 2.007662 | 2.0249 |
| con | tsp40.txt | 8 | 2 | 1.909644 | 1.9408 |
| con | tsp40.txt | 8 | 3 | 1.940893 | 1.9638 |
| con | tsp40.txt | 16 | 1 | 2.362487 | 2.3835 |
| con | tsp40.txt | 16 | 2 | 2.346831 | 2.3832 |
| con | tsp40.txt | 16 | 3 | 2.361985 | 2.4001 |
| seq | tsp50.txt | 0 | 1 | 6.306302 | 6.3595 |
| seq | tsp50.txt | 0 | 2 | 6.303754 | 6.3362 |
| seq | tsp50.txt | 0 | 3 | 6.335857 | 6.3608 |
| con | tsp50.txt | 1 | 1 | 6.235034 | 6.2520 |
| con | tsp50.txt | 1 | 2 | 6.223265 | 6.2432 |
| con | tsp50.txt | 1 | 3 | 6.202053 | 6.2250 |
| con | tsp50.txt | 2 | 1 | 3.500526 | 3.5577 |
| con | tsp50.txt | 2 | 2 | 3.476318 | 3.4955 |
| con | tsp50.txt | 2 | 3 | 3.454803 | 3.4755 |
| con | tsp50.txt | 4 | 1 | 2.238107 | 2.2714 |
| con | tsp50.txt | 4 | 2 | 2.314211 | 2.3521 |
| con | tsp50.txt | 4 | 3 | 2.292557 | 2.3265 |
| con | tsp50.txt | 8 | 1 | 2.632363 | 2.6529 |
| con | tsp50.txt | 8 | 2 | 2.524125 | 2.5525 |
| con | tsp50.txt | 8 | 3 | 2.517567 | 2.5441 |
| con | tsp50.txt | 16 | 1 | 2.761354 | 2.7882 |
| con | tsp50.txt | 16 | 2 | 2.756194 | 2.7877 |
| con | tsp50.txt | 16 | 3 | 2.745453 | 2.7912 |

## 6. Punt pendent (codi) detectat

- `Version_Concurrent/Ant.c`: la branca d'exploracio aleatoria (`random_double(seed) < DProbAletoria`) crida `SeleccionarCiudadNoVisitadaMasCercana(...)` en lloc de `SeleccionarAleatoriamenteCiudadNoVisitada(...)`. Aixo no trenca la concurrencia, pero fa que no hi hagi exploracio aleatoria real (i no coincideix amb el comentari). Revisar-ho abans d'entregar.
