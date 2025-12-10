#include <pthread.h>
#include <stdio.h>
#include "sat.h"

int gen(int x[], int i, int n, BoolFun f) {
    if (i == n) {
        return (*f)(x);
    }
    else {
        int cnt = 0;
        x[i] = 0; 
        cnt += gen(x, i+1, n, f);
        x[i] = 1; 
        cnt += gen(x, i+1, n, f);
        return cnt;
    }
}

typedef struct {
    int *a;
    int i, n, p;
    BoolFun f;
    int cnt;
} Args;

int gen_rec(int x[], int i, int n, int p, BoolFun f);

void *thread_function(void *p) {
    Args *arg = (Args *)p;
    arg->cnt = gen_rec(arg->a, arg->i, arg->n, arg->p, arg->f);
    return NULL;
}

int gen_rec(int x[], int i, int n, int p, BoolFun f) {
    if (p == 1) {
        return gen(x, i, n, f);
    }
    else {
        int result = 0;
        int y[n];
        for (int k=0; k<n; ++k) {
            y[k] = x[k];
        }
        x[i] = 1;
        y[i] = 0;
        pthread_t pid;
        Args args = {y, i+1, n, p/2, f, 0};
        pthread_create(&pid, NULL, thread_function, &args);
        result += gen_rec(x, i+1, n, p/2, f);
        pthread_join(pid, NULL);
        result += args.cnt;
        return result;
    }
}

int recuento(int n, BoolFun f, int p) {
    int x[n];
    p = 1 << p;
    return gen_rec(x, 0, n, p, f);
}
