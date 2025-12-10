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
    nSubasta s; 
    nThread th;
} nSolicitud;

void efe(nThread th);

nSubasta nNuevaSubasta(int n){
    nSubasta s = malloc(sizeof(struct subasta));
    s->n = n;
    s->q = makePriQueue();
    return s;
}    

int nOfrecer(nSubasta s, double oferta, int timeout){
    START_CRITICAL;
    nSolicitud *sol = malloc(sizeof(nSolicitud));
    sol->oferta = oferta;
    sol->estado = TRUE;
    sol->s = s;
    sol->th = nSelf();
    nSelf()->ptr = sol;
    priPut(s->q, sol, sol->oferta);
    while (priLength(s->q) > s->n) {
        nSolicitud *menor = priGet(s->q);
        menor->estado = FALSE;
        if (menor->th == nSelf()) {
            return FALSE;
        }
        else {
            if (menor->th->status == WAIT_SUBASTA_TIMEOUT) {
                nth_cancelThread(menor->th);
        }
        setReady(menor->th);
        }
    }
    
    if (timeout >= 0) {
        nth_programTimer(timeout*1000000LL, efe);
        suspend(WAIT_SUBASTA_TIMEOUT);
    }
    else {
        suspend(WAIT_SUBASTA);
    }
    
    schedule();
    int resultado = (sol->estado == TRUE);
    free(sol);
    END_CRITICAL;
    return resultado;
}

double nAdjudicar(nSubasta s, int *punid){
    START_CRITICAL;
    double recaud = 0.0;
    *punid = 0;
    while (!emptyPriQueue(s->q)) {
        nSolicitud *sol = priGet(s->q);
        if (sol->th->status == WAIT_SUBASTA || 
            sol->th->status == WAIT_SUBASTA_TIMEOUT) {
            if (sol->th->status == WAIT_SUBASTA_TIMEOUT) {
                nth_cancelThread(sol->th);
            }
        recaud += sol->oferta;
        setReady(sol->th);
        (*punid)++;
        }   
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

void efe(nThread th) {
    nSolicitud *sol = (nSolicitud*)th->ptr;
    sol->estado = FALSE;
    priDel(sol->s->q, sol);
}
