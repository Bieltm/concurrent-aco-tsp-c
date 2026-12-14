/*
 * Sistemes Concurrents i Paral·lels - Pràctica 2
 * Grau en Enginyeria Informàtica
 *
 * Autors:
 *   Biel Torruella Mayos - NIF: 48056410A
 *   Pau Tarazaga Carcare - NIF: 49263129G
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
static pthread_mutex_t mutex_millor;
static pthread_mutex_t mutex_feromones;
int millor_index = -1;

// Prototipos Funciones:

//Estructura del fils
typedef struct{
    int id_fil;
    int f_inici;
    int f_final;
    unsigned int randseed;
    int n_iteracions;
} DadesFil;

//Estructura barrera
typedef struct
{
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    int total;
    int completed;
    int fase;
} Barrera;

static Barrera barrera;

static int barrera_init (Barrera *barrera, int fils)
{
    if (barrera == NULL || fils <= 0) {
        return -1;
    }
    int err = pthread_mutex_init(&(barrera->mutex), NULL);
    if (err != 0) {
        fprintf(stderr, "Error inicialitzant mutex barrera: %s\n", strerror(err));
        return -1;
    }
    err = pthread_cond_init(&(barrera->cond), NULL);
    if (err != 0) {
        fprintf(stderr, "Error inicialitzant cond barrera: %s\n", strerror(err));
        pthread_mutex_destroy(&(barrera->mutex));
        return -1;
    }
    barrera->total = fils;
    barrera->completed = 0;
    barrera->fase = 0;
    return 0;

}

static void desbloquejar_mutex (void *arg)
{
    pthread_mutex_unlock((pthread_mutex_t *)arg);
}

static int barrera_wait (Barrera *barrera)
{
    if (barrera == NULL) {
        return -1;
    }

    int err = pthread_mutex_lock(&(barrera->mutex));
    if (err != 0) {
        fprintf(stderr, "Error bloquejant mutex barrera: %s\n", strerror(err));
        return -1;
    }

    int ret = 0;
    pthread_cleanup_push(desbloquejar_mutex, &(barrera->mutex));

    int fase_local = barrera->fase;
    barrera->completed++;

    if (barrera->completed == barrera->total) {
        barrera->completed = 0;
        barrera->fase++;
        err = pthread_cond_broadcast(&(barrera->cond));
        if (err != 0) {
            fprintf(stderr, "Error en broadcast barrera: %s\n", strerror(err));
            ret = -1;
        }
    } else {
        while (fase_local == barrera->fase) {
            err = pthread_cond_wait(&(barrera->cond), &(barrera->mutex));
            if (err != 0) {
                fprintf(stderr, "Error en wait barrera: %s\n", strerror(err));
                ret = -1;
                break;
            }
        }
    }

    pthread_cleanup_pop(1);
    return ret;
}

static int barrera_destroy(Barrera *barrera)
{
    if (barrera == NULL) {
        return -1;
    }

    int ret = 0;

    int err = pthread_cond_destroy(&(barrera->cond));
    if (err != 0) {
        fprintf(stderr, "Error destruint cond barrera: %s\n", strerror(err));
        ret = -1;
    }

    err = pthread_mutex_destroy(&(barrera->mutex));
    if (err != 0) {
        fprintf(stderr, "Error destruint mutex barrera: %s\n", strerror(err));
        ret = -1;
    }

    return ret;
}

static void *ProcesarFormigues(void *arg){
        DadesFil *dades = (DadesFil *)arg;
        int inici = dades->f_inici;
        int final = dades->f_final;
        int iteracions = dades->n_iteracions;
        for (int iter = 0; iter < iteracions; iter++){
            for (int i = inici; i < final; i++){
                memset(&(Hormigas[i]),0,sizeof(TAnt));
                CrearSolucion(&(Hormigas[i]), &dades->randseed);
                pthread_mutex_lock(&mutex_millor);
                if(Hormigas[i].Longitud < MejorHormiga.Longitud || (Hormigas[i].Longitud == MejorHormiga.Longitud && i < millor_index) ){
                    memcpy(&MejorHormiga,&(Hormigas[i]),sizeof(TAnt));
                    millor_index = i;
                    MostrarHormiga(&MejorHormiga);
                    printf("\n");
                }
                pthread_mutex_unlock(&mutex_millor);
            }

            if (barrera_wait(&barrera) != 0){
                return NULL;
            }

            pthread_mutex_lock(&mutex_feromones);
            for (int i = inici; i < final; i++){
                DepositarFeromonasHormiga(&Hormigas[i]);
            }
            pthread_mutex_unlock(&mutex_feromones);

            if (barrera_wait(&barrera) != 0){
                return NULL;
            }

            if (dades->id_fil == 0)
            {
                EvaporarFeromonas();
                if ((iter + 1)% 100 == 0 || iter == iteracions - 1)
                {
                    printf("Iteracio %d/%d completada\n", iter + 1, iteracions);
                }
            }
            if (barrera_wait(&barrera) != 0)
            {
                return NULL;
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

static void alliberar_recursos(pthread_t *tid, DadesFil *dades, FILE *f)
{
    if (f != NULL) {
        fclose(f);
    }
    if (tid != NULL) {
        free(tid);
    }
    if (dades != NULL) {
        free(dades);
    }
    if (Hormigas != NULL) {
        free(Hormigas);
        Hormigas = NULL;
    }
    if (MatrizDistancias != NULL) {
        LiberarMatrizDistancias(MatrizDistancias); /* Revisa firma en Tsp.h */
        MatrizDistancias = NULL;
    }
    if (MatrizFeromonas != NULL) {
        LiberarMatrizDistancias(MatrizFeromonas);  /* Revisa firma en Tsp.h */
        MatrizFeromonas = NULL;
    }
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

    if (NThreads < 1 || NThreads > NHormigas)
    {
        fprintf(stderr, "Error: -t ha de ser entre 1 i el nombre de formigues.\n");
        return 3;
    }
    pthread_t *tid = malloc(sizeof(pthread_t) * NThreads);
    DadesFil  *dades = malloc(sizeof(DadesFil) * NThreads);
    if (tid == NULL || dades == NULL) {
        fprintf(stderr, "[Main] Error reserva memoria fils.\n");
        exit(5);
    }

    int err = pthread_mutex_init(&mutex_millor, NULL);
    if (err != 0) {
        fprintf(stderr, "Error inicialitzant mutex_millor: %s\n", strerror(err));
        alliberar_recursos(tid, dades, NULL);
        return 5;
    }

    err = pthread_mutex_init(&mutex_feromones, NULL);
    if (err != 0) {
        fprintf(stderr, "Error inicialitzant mutex_feromones: %s\n", strerror(err));
        pthread_mutex_destroy(&mutex_millor);
        alliberar_recursos(tid, dades, NULL);
        return 5;
    }

    if (barrera_init(&barrera, NThreads) != 0) {
        fprintf(stderr, "Error inicialitzant la barrera\n");
        pthread_mutex_destroy(&mutex_feromones);
        pthread_mutex_destroy(&mutex_millor);
        alliberar_recursos(tid, dades, NULL);
        return 5;
    }


        int base = NHormigas / NThreads;
        int resid = NHormigas % NThreads;
        for (int i = 0; i < NThreads; i++) {
            dades[i].id_fil   = i;
            dades[i].f_inici  = i * base + (i < resid ? i : resid);
            dades[i].f_final  = dades[i].f_inici + base + (i < resid ? 1 : 0);
            dades[i].randseed = 5 + i;
            dades[i].n_iteracions = NIteraciones;
            err = pthread_create(&tid[i], NULL, ProcesarFormigues, &dades[i]);
            if (err != 0) {
                fprintf(stderr, "Error creant el fil %d: %s\n", i, strerror(err));

                for (int j = 0; j < i; j++) {
                    pthread_cancel(tid[j]);
                }
                for (int j = 0; j < i; j++) {
                    pthread_join(tid[j], NULL);
                }

                barrera_destroy(&barrera);
                pthread_mutex_destroy(&mutex_feromones);
                pthread_mutex_destroy(&mutex_millor);
                alliberar_recursos(tid, dades, NULL);
                return 6;
            }
        }
    for (int i = 0; i < NThreads; i++) {
        err = pthread_join(tid[i], NULL);
        if (err != 0) {
            fprintf(stderr, "Error en pthread_join del fil %d: %s\n", i, strerror(err));
        }
    }

    // Mostramos mejor solución por pantalla.
    double t = TempsReal() - inicio;
    printf("\n[TSP] Tiempo requerido solventar TSP con %d ciudades: %05.6f secs con %d hormigas, %d Threads y %d iteraciones.\n", NCiudades, t, NHormigas, NThreads, NIteraciones);
    printf("      Mejor solución encontrada con longitud %.1f:",MejorHormiga.Longitud);
    MostrarHormiga(&MejorHormiga);
    printf("\n");

    // Escritura solución en fichero salida.
    FILE *f = NULL;
    if (SolucionFileName!=NULL)
    {
        f = fopen(SolucionFileName, "w");
        if (f==NULL) {
            fprintf(stderr, "Error abrir fichero solución %s.\n",SolucionFileName);
            return 2;
        }
        fprintf(f,"\n[TSP] Tiempo requerido solventar TSP con %d ciudades: %05.6f secs con %d hormigas, %d Threads y %d iteraciones.\n", NCiudades, t, NHormigas, NThreads, NIteraciones);
        fprintf(f,"      Mejor solución encontrada con longitud %.1f:",MejorHormiga.Longitud);
        MostrarHormigaFichero(&MejorHormiga, f);
    }

    barrera_destroy(&barrera);

    err = pthread_mutex_destroy(&mutex_feromones);
    if (err != 0) {
        fprintf(stderr, "Error destruint mutex_feromones: %s\n", strerror(err));
    }

    err = pthread_mutex_destroy(&mutex_millor);
    if (err != 0) {
        fprintf(stderr, "Error destruint mutex_millor: %s\n", strerror(err));
    }

    alliberar_recursos(tid, dades, f);
    return 0;
}
