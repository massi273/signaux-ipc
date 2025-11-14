#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

volatile sig_atomic_t action = 0; // pour le fils
pid_t pid_fils = 0;

// Gestionnaire pour le fils
void handle_signal_fils(int sig) {
    if (sig == SIGUSR1)
        action = 1;
    else if (sig == SIGUSR2)
        action = 2;
}

// Gestionnaire pour le père : juste pour réveiller pause()
void handle_signal_pere(int sig) {
    (void)sig;
}

int main() {
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("Erreur fork");
        exit(1);
    }

    if (pid == 0) {
        // === Fils ===
        sleep(1);
        signal(SIGUSR1, handle_signal_fils);
        signal(SIGUSR2, handle_signal_fils);

        int somme = 0;
        for (int i=1;i<=50;i++) somme += i;
        printf("Fils : somme jusqu'à 50 = %d\n", somme);
        fflush(stdout);

        // prévenir le père
        kill(getppid(), SIGUSR1);

        // attendre décision du père
        while(action==0) pause();

        if(action==1) {
            for(int i=51;i<=100;i++) somme += i;
            printf("Fils : somme finale = %d\n", somme);
        } else {
            printf("Fils : arrêté par le père.\n");
        }
        fflush(stdout);
        exit(0);

    } else {
        // === Père ===
        pid_fils = pid;
        signal(SIGUSR1, handle_signal_pere);

        // attendre signal du fils
        pause();

        // saisie dans le flux principal, jamais dans le handler
        char reponse[10];
        printf("Père : le fils a calculé jusqu'à 50. Continuer ? (oui/non) : ");
        fflush(stdout);
        scanf("%9s", reponse);

        if(reponse[0]=='o' || reponse[0]=='O')
            kill(pid_fils, SIGUSR1);
        else
            kill(pid_fils, SIGUSR2);

        // attendre la fin du fils
        wait(NULL);
        printf("Père : le fils est terminé.\n");
    }

    return 0;
}
