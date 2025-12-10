#include <nthread-impl.h>
#include "subasta.h"

// =============================================================
// Implemente a partir de aca el tipo Subasta, puede agregar
// funciones, estructuras o variables que considere necesarias
// =============================================================

struct subasta {
    int n;
    PriQueue *q;
};

typedef struct {
    double oferta;
    int estado;
    nThread th;
} nSolicitud;

nSubasta nNuevaSubasta(int n){
    nSubasta s = malloc(sizeof(struct subasta));
    s->n = n;
    s->q = makePriQueue();
    return s;
}    

int nOfrecer(nSubasta s, double oferta){
    START_CRITICAL;
    nSolicitud *sol = malloc(sizeof(nSolicitud));
    sol->oferta = oferta;
    sol->estado = TRUE;
    sol->th = nSelf();
    priPut(s->q, sol, sol->oferta);
    while (priLength(s->q) > s->n) {
        nSolicitud *menor = priGet(s->q);
        menor->estado = FALSE;
        if (menor->th == nSelf()) {
            return FALSE;
        }
        else {
        setReady(menor->th);
        }
    }
    suspend(WAIT_SUBASTA);
    schedule();
    
    int resultado = (sol->estado == TRUE);
    free(sol);
    END_CRITICAL;
    return resultado;
}

double nAdjudicar(nSubasta s,int *punid ){
    double recaud = 0.0;
    START_CRITICAL;
    *punid = 0;
    while (!emptyPriQueue(s->q)) {
        nSolicitud *sol = priGet(s->q);
        recaud += sol->oferta;
        setReady(sol->th);
        (*punid)++;
    }
    *punid = (s->n - *punid);
    schedule();
    END_CRITICAL;
    return recaud;
}

void nDestruirSubasta(nSubasta s){
    START_CRITICAL;
    while (!emptyPriQueue(s->q)) {
        nSolicitud *sol = priGet(s->q);
        free(sol);
    }
    destroyPriQueue(s->q);
    free(s);
    END_CRITICAL;
}
