/*
 * Sistemes Concurrents i Paral·lels - Pràctica 2
 * Grau en Enginyeria Informàtica
 *
 * Autors:
 *   Nom Cognom1 Cognom2 - NIF: 12345678X
 *   Nom Cognom1 Cognom2 - NIF: 87654321Y
 *
 * Fitxer: AntTspCon.c
 * Descripció: Funcions de l'algorisme ACO (construcció de solucions,
 *             dipòsit i evaporació de feromones).
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

#include "Ant.h"

TAnt MejorHormiga;

// Prototipos Funciones:

//Estructura del fils
typedef struct{
    int id_fil;
    int f_inici;
    int f_final;
    unsigned int randseed;
} DadesFil;

static void *ProcesarFormigues(void *arg){
        DadesFil *dades = (DadesFil *)arg;
        int inici = dades->f_inici;
        int final = dades->f_final;
        unsigned int seed = dades->randseed;
        for (int i = inici; i < final; i++){
            memset(&(Hormigas[i]),0,sizeof(TAnt));
             CrearSolucion(&(Hormigas[i]), &seed);
             if(Hormigas[i].Longitud < MejorHormiga.Longitud){
                 memcpy(&MejorHormiga,&(Hormigas[i]),sizeof(TAnt));
                 MostrarHormiga(&MejorHormiga);
                 printf("\n");
                 }

        }
    return NULL;
}
/* Retorna el temps real (monotònic) en segons. */
static double TempsReal(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}
int main(int argc, char **argv)
{
    char *CiudadesFileName=NULL, *SolucionFileName=NULL;
    int NIteraciones=DN_ITERACIONES, NThreads=1;
    int par;

    // Procesar argumentos
    if (argc > 11) {
        fprintf(stderr, "Uso: AntTspSec [-c <fic_ciudades>] [-s <fichero_sol>] [-h <num_hormigas>] [-i <num_iteraciones>] [-t <num_hilos>]\n");
        return 1;
    }

    // Procesar parámetros opcionales
    for(par=1; par<argc && argv[par][0]=='-'; par++)
    {
        if (argv[par][0]=='-')
        {
            switch(argv[par][1])
            {
                case 'c':
                    CiudadesFileName = argv[++par];
                    break;

                case 's':
                    SolucionFileName = argv[++par];
                    break;

                case 'h':
                    NHormigas = atoi(argv[++par]);
                    break;

                case 'i':
                    NIteraciones = atoi(argv[++par]);
                    break;

                case 't':
                    NThreads = atoi(argv[++par]);
                    break;

                default:
                    fprintf(stderr, "Error, el parametro opcional %d es incorrecto (%s).\n", par, argv[par]);
                    return 2;
            }
        }
    }

    //srand(time(NULL));
    srand(5);

    if (CiudadesFileName==NULL)
        Inicializar_Ciudades_Random();
    else
        Inicializar_Ciudades_Fichero(CiudadesFileName);

    // Reservar memoria hormigas
    Hormigas = malloc(sizeof(TAnt)*NHormigas);
    if (Hormigas==NULL)  {
        fprintf(stderr,"[Main] Error reserva memoria vector hormigas.\n");
        exit(5);
    }

    double inicio = TempsReal();

    MejorHormiga.Longitud = 1e30;

    if (NThreads < 1 || NThreads > NHormigas) {
            fprintf(stderr, "Error: -t ha de ser entre 1 i el nombre de formigues.\n");
            return 3;
        }
        pthread_t *tid = malloc(sizeof(pthread_t) * NThreads);
        DadesFil  *dades = malloc(sizeof(DadesFil) * NThreads);
        if (tid == NULL || dades == NULL) {
            fprintf(stderr, "[Main] Error reserva memoria fils.\n");
            exit(5);
        }


        int base = NHormigas / NThreads;
        int resid = NHormigas % NThreads;
        for (int i = 0; i < NThreads; i++) {
            dades[i].id_fil   = i;
            dades[i].f_inici  = i * base + (i < resid ? i : resid);
            dades[i].f_final  = dades[i].f_inici + base + (i < resid ? 1 : 0);
            dades[i].randseed = 5 + i;
            if (pthread_create(&tid[i], NULL, ProcesarFormigues, &dades[i]) != 0) {
                fprintf(stderr, "Error creant el fil %d.\n", i);
                exit(6);
            }
        }
        for (int i = 0; i < NThreads; i++) {
            if (pthread_join(tid[i], NULL) != 0) {
                fprintf(stderr, "Error en join del fil %d.\n", i);
                exit(7);
            }
        }

    // Mostramos mejor solución por pantalla.
    double t = TempsReal() - inicio;
    printf("\n[TSP] Tiempo requerido solventar TSP con %d ciudades: %05.6f secs con %d hormigas, %d Threads y %d iteraciones.\n", NCiudades, t, NHormigas, NThreads, NIteraciones);
    printf("      Mejor solución encontrada con longitud %.1f:",MejorHormiga.Longitud);
    MostrarHormiga(&MejorHormiga);
    printf("\n");

    // Escritura solución en fichero salida.
    if (SolucionFileName!=NULL)
    {
        FILE *f = fopen(SolucionFileName, "w");
        if (f==NULL) {
            fprintf(stderr, "Error abrir fichero solución %s.\n",SolucionFileName);
            return 2;
        }
        fprintf(f,"\n[TSP] Tiempo requerido solventar TSP con %d ciudades: %05.6f secs con %d hormigas, %d Threads y %d iteraciones.\n", NCiudades, t, NHormigas, NThreads, NIteraciones);
        fprintf(f,"      Mejor solución encontrada con longitud %.1f:",MejorHormiga.Longitud);
        MostrarHormigaFichero(&MejorHormiga, f);
    }

    free(tid);
    free(dades);
    return 0;
}
