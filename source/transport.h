// Transport réseau de SoulFu (jeu en ligne, serveur dédié).
// Ces fonctions cachent ENet (source/enet/, licence MIT) : le moteur n'en voit que des types simples.
// Le code est dans source/enet/transport.c, compilé à part du moteur, pour que les noms d'ENet
// et ceux de SoulFu ne se mélangent pas.
#ifndef SOULFU_TRANSPORT_H
#define SOULFU_TRANSPORT_H

#define TRANSPORT_CANAL_RAPIDE  0   // Positions et touches : un paquet perdu est remplacé par le suivant
#define TRANSPORT_CANAL_GARANTI 1   // Arrivées, départs, refus... : renvoyé jusqu'à ce qu'il arrive, dans l'ordre
#define TRANSPORT_CANAUX        2

#define TRANSPORT_RIEN        0
#define TRANSPORT_CONNEXION   1
#define TRANSPORT_DECONNEXION 2
#define TRANSPORT_MESSAGE     3

#define TRANSPORT_TAILLE_MAX  1024  // Plus gros message accepté : tout le reste est refusé par ENet

typedef struct
{
    int type;                       // TRANSPORT_...
    int pair;                       // Numéro de l'autre machine, de 0 à max-1 (toujours 0 pour un client)
    int canal;
    const unsigned char* donnees;   // Valable jusqu'au prochain transport_attendre()
    int taille;
} TRANSPORT_EVENEMENT;

int  transport_demarrer(void);
int  transport_serveur(unsigned short port, int max_pairs);
int  transport_client(const char* adresse, unsigned short port);
int  transport_attendre(TRANSPORT_EVENEMENT* evenement);
int  transport_envoyer(int pair, int canal, const void* donnees, int taille);
void transport_vider(void);
void transport_couper(int pair, int tout_de_suite);
unsigned int transport_octets_envoyes(void);
unsigned int transport_octets_recus(void);
unsigned int transport_ping(int pair);
unsigned int transport_pertes(int pair);          // Paquets perdus, sur 65536
void transport_adresse(int pair, char* texte, int taille);
void transport_fermer(void);

#endif
