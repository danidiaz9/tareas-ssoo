#include <pthread.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

#include "disco.h"

void discoInit(void) {
  
}

void discoDestroy(void) {
    
}

// declare aca sus variables globales
int dama_ticket = 0, varon_ticket = 0;
int dama_display = 0, varon_display = 0;
char *dama_encolada = "";
char *varon_encolado = "";
int dama_en_espera = 0, varon_en_espera = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

char *dama(char *nom) {
  pthread_mutex_lock(&mutex);
  // Saco numerito
  int ticket = dama_ticket++;
  // Espero mi turno
  while (ticket != dama_display) {
    pthread_cond_wait(&cond, &mutex);
  }
  // Busco pareja
  dama_encolada = nom;
  dama_en_espera = 1;
  while (!varon_en_espera) {
    pthread_cond_wait(&cond, &mutex);
  }
  // Me emparejo
  char *pareja = varon_encolado;
  varon_en_espera = 0;
  pthread_cond_broadcast(&cond);
  while (dama_en_espera) {
    pthread_cond_wait(&cond, &mutex);
  }
  dama_display++;
  pthread_cond_broadcast(&cond);
  pthread_mutex_unlock(&mutex);
  return pareja;
}

char *varon(char *nom) {
  pthread_mutex_lock(&mutex);
  // Saco numerito
  int ticket = varon_ticket++;
  // Espero mi turno
  while (ticket != varon_display) {
    pthread_cond_wait(&cond, &mutex);
  }
  // Busco pareja
  varon_encolado = nom;
  varon_en_espera = 1;
  while (!dama_en_espera) {
    pthread_cond_wait(&cond, &mutex);
  }
  // Me emparejo
  char *pareja = dama_encolada;
  dama_en_espera = 0;
  pthread_cond_broadcast(&cond);
  while (varon_en_espera) {
    pthread_cond_wait(&cond, &mutex);
  }
  varon_display++;
  pthread_cond_broadcast(&cond);
  pthread_mutex_unlock(&mutex);
  return pareja;
}
