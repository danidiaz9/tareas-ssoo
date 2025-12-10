#define _XOPEN_SOURCE 500
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <pthread.h>
#include "pss.h"
#include "rwlock.h"

typedef enum { READER, WRITER } Kind;

typedef struct {
    int ready; 
    pthread_cond_t cond;
} Request;

struct rwlock {
    pthread_mutex_t mutex;
    Queue *wq;  // Cola de escritores pendientes
    Queue *rq;  // Cola de lectores pendientes
    int active_readers;
    int active_writer;
};

RWLock *makeRWLock() {
    RWLock *rwl = malloc(sizeof(RWLock));
    pthread_mutex_init(&rwl->mutex, NULL);
    rwl->wq = makeQueue();
    rwl->rq = makeQueue();
    rwl->active_readers = 0;
    rwl->active_writer = 0;
    return rwl;
}

void destroyRWLock(RWLock *rwl) {
    destroyQueue(rwl->wq);
    destroyQueue(rwl->rq);
    pthread_mutex_destroy(&rwl->mutex);
    free(rwl);
}

// Función auxiliar para encolar solicitudes
static void enqueue_request(RWLock *rwl, Kind kind) {
    Request *req = malloc(sizeof(Request));
    req->ready = 0;
    pthread_cond_init(&req->cond, NULL);
    
    if (kind == WRITER) {
        put(rwl->wq, req);
    } else {
        put(rwl->rq, req);
    }
    
    while (!req->ready) {
        pthread_cond_wait(&req->cond, &rwl->mutex);
    }
    
    free(req);  // Liberar memoria después de despertar
}

void enterRead(RWLock *rwl) {
    pthread_mutex_lock(&rwl->mutex);
    
    // Si hay un escritor activo o algún escritor pendiente, el lector debe esperar
    if (rwl->active_writer || !emptyQueue(rwl->wq)) {
        enqueue_request(rwl, READER);
    } else {
        // Si no hay escritores, el lector puede entrar
        rwl->active_readers++;
    }
    
    pthread_mutex_unlock(&rwl->mutex);
}

void exitRead(RWLock *rwl) {
    pthread_mutex_lock(&rwl->mutex);
    
    rwl->active_readers--;
    
    if (rwl->active_readers == 0 && !emptyQueue(rwl->wq)) {
        // Si no hay más lectores, activamos el siguiente escritor (si lo hay)
        Request *next = get(rwl->wq);
        rwl->active_writer = 1;
        next->ready = 1;
        pthread_cond_signal(&next->cond);
    }
    
    pthread_mutex_unlock(&rwl->mutex);
}

void enterWrite(RWLock *rwl) {
    pthread_mutex_lock(&rwl->mutex);
    
    // Si hay lectores activos o un escritor activo, el escritor debe esperar
    if (rwl->active_readers > 0 || rwl->active_writer) {
        enqueue_request(rwl, WRITER);
    } else {
        // Si no hay lectores ni escritores, el escritor puede entrar
        rwl->active_writer = 1;
    }
    
    pthread_mutex_unlock(&rwl->mutex);
}

void exitWrite(RWLock *rwl) {
    pthread_mutex_lock(&rwl->mutex);
    
    rwl->active_writer = 0;
    
    // Si hay lectores pendientes, los activamos
    if (!emptyQueue(rwl->rq)) {
        while (!emptyQueue(rwl->rq)) {
            Request *reader = get(rwl->rq);
            reader->ready = 1;
            rwl->active_readers++;
            pthread_cond_signal(&reader->cond);
        }
    } else if (!emptyQueue(rwl->wq)) {
        // Si no hay lectores pendientes, activamos un escritor
        Request *writer = get(rwl->wq);
        rwl->active_writer = 1;
        writer->ready = 1;
        pthread_cond_signal(&writer->cond);
    }
    
    pthread_mutex_unlock(&rwl->mutex);
}
