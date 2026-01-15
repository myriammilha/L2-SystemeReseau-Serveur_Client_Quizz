/**
 * @file client.c
 * @author GANGAT Bilal 11700037
 *         SLIMANI Missipssa 11925027
 *         MILHA Myriam 11705416
 * @brief Client quizz – communication TCP
 * @version 1.0
 * @date 2021-05-16
 */

#include <stdlib.h>
#include <stdio.h>
#include <netinet/in.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdbool.h>

#define couleur(param) printf("\033[%sm", param)
#define BUFFER_SIZE 256

static int read_fixed(int sock, char *buf) {
    ssize_t n = read(sock, buf, BUFFER_SIZE);
    if (n <= 0) return (int)n;      /* 0 = serveur a fermé, <0 = erreur */
    buf[BUFFER_SIZE - 1] = '\0';    /* sécurité */
    return (int)n;
}

/***********************************************************************/
static int demande(int sock, char *reponse, char *question) {
    int continuer = 0;

    do {
        int n = read_fixed(sock, question);
        if (n <= 0) {
            printf("Connexion fermée par le serveur.\n");
            return 1;
        }

        if (strcmp(question, "STOP") == 0) {
            couleur("31");
            printf("\nLe serveur doit redémarrer, veuillez finir votre partie.\n\n");
            couleur("0");

            n = read_fixed(sock, question);
            if (n <= 0) {
                printf("Connexion fermée par le serveur.\n");
                return 1;
            }
        }

        couleur("33");
        printf("%s\n", question);
        couleur("0");

        if (continuer == 0) printf("votre choix : ");
        else printf("votre nom : ");

        scanf("%255s", reponse);

        if (write(sock, reponse, BUFFER_SIZE) < 0) {
            perror("Erreur send client");
            return 1;
        }

        continuer++;
    } while ((strcmp(reponse, "2") != 0) && (continuer < 2));

    if (strcmp(reponse, "2") == 0) {
        printf("Vous avez demandé la fermeture du jeu.\n");
        return 1;
    }

    return 0;
}

/***********************************************************************/
static int jeu(int sock, char *reponse, char *question, char *envoi) {
    int x = 0;

    /* première lecture: numéro de question (reprise) */
    int n = read_fixed(sock, question);
    if (n <= 0) {
        printf("Connexion fermée par le serveur.\n");
        return 0;
    }
    x = atoi(question);

    do {
        n = read_fixed(sock, reponse);
        if (n <= 0) {
            printf("Connexion fermée par le serveur.\n");
            return 0;
        }

        if (strcmp(reponse, "STOP") == 0) {
            couleur("31");
            printf("\nLe serveur doit redémarrer, veuillez finir votre partie.\n\n");
            couleur("0");

            n = read_fixed(sock, reponse);
            if (n <= 0) {
                printf("Connexion fermée par le serveur.\n");
                return 0;
            }
        }

        couleur("35");
        printf("%s\n", reponse);
        couleur("0");

        printf("choix : ");
        scanf("%255s", envoi);

        if (write(sock, envoi, BUFFER_SIZE) < 0) {
            perror("Erreur send client");
            return 0;
        }

        x++;

        if ((strcmp(envoi, "q") == 0) || (x == 5)) {
            n = read_fixed(sock, reponse); /* score */
            if (n <= 0) {
                printf("Connexion fermée par le serveur.\n");
                return 0;
            }
        }

    } while ((strcmp(envoi, "q") != 0) && (x < 5));

    if (strcmp(envoi, "q") == 0) {
        printf("Vous avez demandé la fermeture du jeu.\n");
    }

    couleur("32");
    printf("votre score est de : %s\nfin de la partie!\n", reponse);
    couleur("0");

    return 0;
}

/***********************************************************************/
static void init_sockaddr_in(struct sockaddr_in *serveur,
                            unsigned short port_serveur,
                            char *ip_serveur) {
    serveur->sin_family = AF_INET;
    serveur->sin_port = htons(port_serveur);
    inet_aton(ip_serveur, (struct in_addr *)&serveur->sin_addr);
}

static int initialiser_socket(char *ip_serveur, short port_serveur, struct sockaddr_in *serveur) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Erreur création socket client");
        exit(EXIT_FAILURE);
    }

    init_sockaddr_in(serveur, port_serveur, ip_serveur);

    if (connect(sock, (struct sockaddr *)serveur, sizeof(struct sockaddr_in)) < 0) {
        perror("Erreur connexion au serveur");
        exit(EXIT_FAILURE);
    }

    return sock;
}

static void echange_avec_serveur(int sock) {
    char reponse[BUFFER_SIZE] = {0};
    char question[BUFFER_SIZE] = {0};
    char envoi[BUFFER_SIZE] = {0};

    if (demande(sock, reponse, question) == 0) {
        jeu(sock, reponse, question, envoi);
    }
}

/***********************************************************************/
int main(int argc, char **argv) {
    struct sockaddr_in serveur;
    short port_serveur;
    char *ip_serveur;
    int sock;

    if (argc != 3) {
        fprintf(stderr, "usage: %s host port\n", argv[0]);
        return EXIT_FAILURE;
    }

    ip_serveur = argv[1];
    port_serveur = atoi(argv[2]);

    printf("Connexion au serveur\n");
    sock = initialiser_socket(ip_serveur, port_serveur, &serveur);

    echange_avec_serveur(sock);

    close(sock);
    return EXIT_SUCCESS;
}
