#include <stdlib.h>
#include <stdio.h>    // printf
#include <unistd.h>   // sleep
#include <pthread.h>
// t6.c
#include "pss.h"
#include "postulacion.h"
#include "spinlocks.h"

typedef struct {
    Estudiante *est;
    double *ranking;
    int *sl;
} Postulacion;

PriQueue *priQueue[N];
int postulacionTrabajos[N];
int slm;

void iniciarPostulaciones() {
    slm = OPEN;
    for (int i = 0; i < N; i++) {
        priQueue[i] = makePriQueue();
        postulacionTrabajos[i] = -1;
    }
}

void destruirPostulaciones() {
    for (int i = 0; i < N; i++) {
        destroyPriQueue(priQueue[i]);
    }
}

void postularTrabajo(Estudiante *est, int *preferencias, double *rank) {
    spinLock(&slm);
    est->trabajo_id = -1;
    int sl = CLOSED;
    Postulacion postulacion = {est, rank, &sl};
    for (int i = 0; i < N; i++) {
        if (postulacionTrabajos[i]==-1 && preferencias[i]) {
            priPut(priQueue[i], &postulacion, rank[i]);
        }
    }
    spinUnlock(&slm);
    spinLock(&sl);
}

int cerrarPostulacion(int i) {
    while (postulacionTrabajos[i] == -1) {
        spinLock(&slm);
        while (!emptyPriQueue(priQueue[i])) {
            Postulacion *ppostulacion = priGet(priQueue[i]);
            if (ppostulacion->est->trabajo_id == -1) {
                postulacionTrabajos[i] = ppostulacion->est->id;
                ppostulacion->est->trabajo_id = i;
                for (int j = 0; j < N; j++) {
                    priDel(priQueue[j], ppostulacion);
                }
                spinUnlock(ppostulacion->sl);
                break;
            }
        }
        spinUnlock(&slm);
        if(postulacionTrabajos[i] != -1){
            return postulacionTrabajos[i];
        }
    }
    return postulacionTrabajos[i];
}
