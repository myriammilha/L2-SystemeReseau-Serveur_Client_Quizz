/**
 * @file server.c
 * @author GANGAT Bilal 11700037
 *         SLIMANI Missipssa 11925027
 *         MILHA Myriam 11705416
 * @brief Serveur multi-threadé – Quizz avec sauvegarde + graceful shutdown
 * @version 1.0
 * @date 2021-05-16
 */

#include <stdlib.h>
#include <stdio.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>

#define FAUX 0
#define VRAI 1

#define BUFFER_SIZE 256
#define NB_THREAD 20
#define couleur(param) printf("\033[%sm", param)

/* ==================== Variables globales ==================== */
volatile sig_atomic_t shutdown_requested = 0;
char continue_a_travailler = VRAI;

int sock;      /* socket d'écoute */
int sock_pipe; /* socket client accept() */
int *arg;

int quest;
int score;
char nom[BUFFER_SIZE];

/* ==================== Questions / Réponses ==================== */
char *questions[] = {
    "-Quelle est la capitale de France ?",
    "-Comment dit-on <Bienvenue> en anglais ?",
    "-Quelle est la formule chimique de l'eau ?",
    "-Ou se trouve le BigBen ?",
    "-Qui a gagné la coupe du monde 2014 ?"
};

char *rep[] = {
    "paris",
    "welcome",
    "h2o",
    "londres",
    "allemagne"
};

/* ==================== Utilitaires ==================== */
static void send_fixed(int fd, const char *msg) {
    char buf[BUFFER_SIZE] = {0};
    snprintf(buf, sizeof(buf), "%s", msg);
    if (write(fd, buf, BUFFER_SIZE) < 0) {
        /* pas fatal : client peut s'être déconnecté */
        perror("Erreur write serveur");
    }
}

/* ==================== Signal handler (serveur) ==================== */
/* Arrêt uniquement quand Ctrl+C est fait côté serveur */
static void graceful_shutdown(int sig) {
    (void)sig;
    shutdown_requested = 1;
    continue_a_travailler = FAUX;

    /* débloque accept() */
    if (sock >= 0) close(sock);

    /* éviter de relancer le handler si on spam Ctrl+C */
    signal(SIGINT, SIG_IGN);

    write(STDOUT_FILENO, "\n[Serveur] Arrêt demandé...\n", 27);
}

/* ==================== Fonctions métier ==================== */
static void convert(int socket_fd, char *tab, int n) {
    snprintf(tab, BUFFER_SIZE, "%d", n);
    send_fixed(socket_fd, tab);
}

static void quitter(int socket_fd) {
    close(socket_fd);
    printf("[Serveur] Client déconnecté\n");
}

static void *demande(int socket_fd, char *nom_out) {
    char id[BUFFER_SIZE] = {0};

    send_fixed(socket_fd, "Entrez votre nom d'utilisateur: ");

    ssize_t n = read(socket_fd, id, BUFFER_SIZE);
    if (n <= 0) { /* 0 = client a quitté, <0 = erreur */
        return NULL;
    }

    /* sécurité : garantir terminaison */
    id[BUFFER_SIZE - 1] = '\0';

    if (strcmp(id, "2") == 0) {
        quitter(socket_fd);
        return NULL;
    }

    strcpy(nom_out, id);
    return nom_out;
}

static int menu(int socket_fd) {
    char retour[BUFFER_SIZE] = {0};
    char *menu_txt =
        "\nQuelle action souhaitez-vous réaliser ?\n"
        "  1 - Débuter le jeu\n"
        "  2 - Quitter\n";

    send_fixed(socket_fd, menu_txt);

    ssize_t n = read(socket_fd, retour, BUFFER_SIZE);
    if (n <= 0) return 0;
    retour[BUFFER_SIZE - 1] = '\0';

    if (strcmp(retour, "1") == 0) return 1;

    quitter(socket_fd);
    return 0;
}

static int chargement(const char *nom_joueur) {
    FILE *f = fopen("./save.txt", "a+");
    char pseudo[BUFFER_SIZE] = {0};

    if (!f) return 0;

    while (fscanf(f, "%s\t%d\t%d", pseudo, &quest, &score) != EOF) {
        if (strcmp(pseudo, nom_joueur) == 0) {
            fclose(f);
            return 1;
        }
    }

    fclose(f);
    return 0;
}

static void sauvegarde(const char *nom_joueur, int q, int s) {
    FILE *f = fopen("./save.txt", "a+");
    if (!f) return;

    fprintf(f, "%s\t%d\t%d\n", nom_joueur, q, s);
    fclose(f);
}

static int culture_g(int socket_fd, int question, int score_local) {
    char reponse[BUFFER_SIZE] = {0};
    char tmp[BUFFER_SIZE] = {0};

    convert(socket_fd, tmp, question);

    for (int i = question; i < 5; i++) {
        send_fixed(socket_fd, questions[i]);

        ssize_t n = read(socket_fd, reponse, BUFFER_SIZE);
        if (n <= 0) {
            printf("[Serveur] Client déconnecté en cours de partie\n");
            return 0;
        }
        reponse[BUFFER_SIZE - 1] = '\0';

        if (strcmp(reponse, "q") == 0) {
            sauvegarde(nom, i, score_local);
            convert(socket_fd, tmp, score_local);
            quitter(socket_fd);
            return 0;
        }

        if (strcmp(reponse, rep[i]) == 0) {
            score_local++;
            couleur("32");
            printf("Bonne réponse (score=%d)\n", score_local);
        } else {
            couleur("31");
            printf("Mauvaise réponse (score=%d)\n", score_local);
        }
        couleur("0");

        if (i == 4) {
            sauvegarde(nom, 0, 0);
            convert(socket_fd, tmp, score_local);
        }
    }

    return 0;
}

/* ==================== Réseau ==================== */
static int initialiser_socket(short port) {
    struct sockaddr_in serveur;
    int s;

    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        perror("Erreur socket");
        exit(EXIT_FAILURE);
    }

    serveur.sin_family = AF_INET;
    serveur.sin_port = htons(port);
    serveur.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(s, (struct sockaddr *)&serveur, sizeof(serveur)) < 0) {
        perror("Erreur bind");
        exit(EXIT_FAILURE);
    }

    if (listen(s, 2) < 0) {
        perror("Erreur listen");
        exit(EXIT_FAILURE);
    }

    printf("[Serveur] En écoute sur le port %d\n", port);
    return s;
}

/* ==================== Thread client ==================== */
static void *echange_avec_client(void *p) {
    int socket_fd = *(int *)p;
    free(p);

    if (!menu(socket_fd) || !demande(socket_fd, nom)) {
        close(socket_fd);
        pthread_exit(NULL);
    }

    if (chargement(nom))
        culture_g(socket_fd, quest, score);
    else
        culture_g(socket_fd, 0, 0);

    /* Si arrêt serveur demandé : prévenir le client (non bloquant) */
    if (shutdown_requested) {
        send_fixed(socket_fd, "STOP");
    }

    close(socket_fd);
    pthread_exit(NULL);
}

/* ==================== MAIN ==================== */
int main(int argc, char **argv) {
    struct sockaddr_in client;
    socklen_t len = sizeof(client);
    pthread_t th[NB_THREAD];
    int i = 0;

    if (argc != 2) {
        fprintf(stderr, "usage: %s port\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    /* IMPORTANT: éviter que le serveur meure si write() sur socket fermée */
    signal(SIGPIPE, SIG_IGN);

    /* Ctrl+C côté serveur = arrêt */
    signal(SIGINT, graceful_shutdown);

    sock = initialiser_socket(atoi(argv[1]));

    while (continue_a_travailler == VRAI &&
           (sock_pipe = accept(sock, (struct sockaddr *)&client, &len)) > 0) {

        arg = malloc(sizeof(int));
        *arg = sock_pipe;

        if (i < NB_THREAD) {
            pthread_create(&th[i++], NULL, echange_avec_client, arg);
        } else {
            /* trop de clients -> on ferme la connexion */
            send_fixed(sock_pipe, "STOP");
            close(sock_pipe);
            free(arg);
        }
    }

    for (int j = 0; j < i; j++) {
        pthread_join(th[j], NULL);
    }

    return EXIT_SUCCESS;
}
