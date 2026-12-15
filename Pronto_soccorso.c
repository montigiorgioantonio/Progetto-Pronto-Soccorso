#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>

#define NUM_PAZIENTI 12
#define NUM_MEDICI 3

typedef struct {
    int id;
    sem_t visita_finita;
} Paziente;

Paziente *coda[NUM_PAZIENTI];
int testa = 0;
int fondo = 0;
int in_coda = 0;

pthread_mutex_t mutex_coda;
sem_t pazienti_in_attesa;

void *funzione_paziente(void *arg) {

    Paziente *p = (Paziente *)arg;
    unsigned int seme = time(NULL) + p->id;

    printf("Paziente %d: arriva al pronto soccorso.\n", p->id);

    pthread_mutex_lock(&mutex_coda);
    coda[fondo] = p;
    fondo = (fondo + 1) % NUM_PAZIENTI;
    in_coda++;
    printf("Paziente %d: entra in coda (in attesa: %d).\n", p->id, in_coda);
    pthread_mutex_unlock(&mutex_coda);

    sem_post(&pazienti_in_attesa);

    sem_wait(&p->visita_finita);
    printf("Paziente %d: dimesso.\n", p->id);

    return NULL;
}

void *funzione_medico(void *arg) {

    int id = *(int *)arg;
    unsigned int seme = time(NULL) + 100 + id;

    while (1) {

        sem_wait(&pazienti_in_attesa);

        pthread_mutex_lock(&mutex_coda);
        if (in_coda == 0) {
            pthread_mutex_unlock(&mutex_coda);
            break;
        }
        Paziente *p = coda[testa];
        testa = (testa + 1) % NUM_PAZIENTI;
        in_coda--;
        pthread_mutex_unlock(&mutex_coda);

        printf("Medico %d: inizia la visita del paziente %d.\n", id, p->id);
        printf("Medico %d: ha finito la visita del paziente %d.\n", id, p->id);

        sem_post(&p->visita_finita);
    }

    printf("Medico %d: turno terminato.\n", id);

    return NULL;
}

int main() {

    pthread_t tid_pazienti[NUM_PAZIENTI];
    pthread_t tid_medici[NUM_MEDICI];
    Paziente pazienti[NUM_PAZIENTI];
    int id_medici[NUM_MEDICI];
    int i;

    if (pthread_mutex_init(&mutex_coda, NULL) != 0) {
        perror("pthread_mutex_init");
        return 1;
    }

    if (sem_init(&pazienti_in_attesa, 0, 0) != 0) {
        perror("sem_init");
        return 1;
    }

    for (i = 0; i < NUM_PAZIENTI; i++) {
        pazienti[i].id = i + 1;
        if (sem_init(&pazienti[i].visita_finita, 0, 0) != 0) {
            perror("sem_init");
            return 1;
        }
    }

    for (i = 0; i < NUM_MEDICI; i++) {
        id_medici[i] = i + 1;
        if (pthread_create(&tid_medici[i], NULL, funzione_medico, &id_medici[i]) != 0) {
            perror("pthread_create");
            return 1;
        }
    }

    for (i = 0; i < NUM_PAZIENTI; i++) {
        if (pthread_create(&tid_pazienti[i], NULL, funzione_paziente, &pazienti[i]) != 0) {
            perror("pthread_create");
            return 1;
        }
    }

    for (i = 0; i < NUM_PAZIENTI; i++) {
        pthread_join(tid_pazienti[i], NULL);
    }

    for (i = 0; i < NUM_MEDICI; i++) {
        sem_post(&pazienti_in_attesa);
    }

    for (i = 0; i < NUM_MEDICI; i++) {
        pthread_join(tid_medici[i], NULL);
    }

    for (i = 0; i < NUM_PAZIENTI; i++) {
        sem_destroy(&pazienti[i].visita_finita);
    }
    sem_destroy(&pazienti_in_attesa);
    pthread_mutex_destroy(&mutex_coda);

    printf("Pronto soccorso chiuso.\n");

    return 0;
}