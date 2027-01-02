// Faux joueur pour essayer le serveur dédié sans écran ni manette (voir notes/tests/reseau.sh).
// Il parle au serveur exactement comme le jeu (source/reseau.c) : défi, mot de passe, touches, positions.
//
// Construire (depuis la racine du dépôt) :
//   gcc -O2 -Isource -o /tmp/bot-reseau notes/tests/bot-reseau.c source/enet/*.c -lm
// Lancer :
//   /tmp/bot-reseau --serveur 127.0.0.1:17859 --motdepasse test --mode marche --duree 20
// Modes : marche (tourne en carré et appuie sur attaque), regarde (ne bouge pas, note ce qu'il voit),
//         pirate (envoie des paquets abîmés), rafale (envoie trop de paquets).
// --faux-jeu : se présente avec une autre version du jeu.  --sortie f.csv : positions reçues.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>
#include <unistd.h>
#include "transport.h"
#include "sha256.c"

#define MSG_DEFI 1
#define MSG_BIENVENUE 2
#define MSG_ARRIVEE 3
#define MSG_DEPART 4
#define MSG_REFUS 5
#define MSG_ETAT 6
#define MSG_BONJOUR 10
#define MSG_GESTES 11

static unsigned int ms(void)
{
    struct timeval t;
    gettimeofday(&t, NULL);
    return (unsigned int) (t.tv_sec * 1000 + t.tv_usec / 1000);
}

static void e16(unsigned char* p, unsigned int v) { p[0] = v; p[1] = v >> 8; }
static void e32(unsigned char* p, unsigned int v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
static unsigned int l16(const unsigned char* p) { return p[0] | (p[1] << 8); }
static unsigned int l32(const unsigned char* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int) p[3] << 24); }
static float lf(const unsigned char* p) { unsigned int v = l32(p); float f; memcpy(&f, &v, 4); return f; }

int main(int argc, char* argv[])
{
    char adresse[128] = "127.0.0.1", mot[65] = "", mode[16] = "marche", nom[17] = "", *sortie = NULL, *dp;
    int port = 17859, duree = 20, classe = 0, faux = 0, i, b;
    unsigned char empreinte[32], message[256], appuis[4] = {0}, relaches[4] = {0};
    RESEAU_SHA256 s;
    FILE* f;
    unsigned char morceau[4096];
    size_t lu;
    TRANSPORT_EVENEMENT e;
    unsigned int debut, dernier_envoi = 0, numero = 0, etats = 0, premier_etat = 0, dernier_etat = 0;
    int etat = 0, place = -1, refus = -1, arrivees = 0;
    float premier_xy[4][2], dernier_xy[4][2], chemin[4];
    int vu[4] = {0};
    int cote_courant = -1, attend_virage = 0, virages = 0;
    unsigned int heure_virage = 0, total_retard = 0, max_retard = 0;
    float direction[4][2] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 } };
    FILE* csv = NULL;

    for(i = 1; i < argc; i++)
    {
        if(!strcmp(argv[i], "--serveur") && i+1 < argc) { strncpy(adresse, argv[++i], 127); dp = strrchr(adresse, ':'); if(dp) { *dp = 0; port = atoi(dp+1); } }
        else if(!strcmp(argv[i], "--motdepasse") && i+1 < argc) strncpy(mot, argv[++i], 64);
        else if(!strcmp(argv[i], "--mode") && i+1 < argc) strncpy(mode, argv[++i], 15);
        else if(!strcmp(argv[i], "--duree") && i+1 < argc) duree = atoi(argv[++i]);
        else if(!strcmp(argv[i], "--classe") && i+1 < argc) classe = atoi(argv[++i]);
        else if(!strcmp(argv[i], "--nom") && i+1 < argc) strncpy(nom, argv[++i], 16);
        else if(!strcmp(argv[i], "--sortie") && i+1 < argc) sortie = argv[++i];
        else if(!strcmp(argv[i], "--faux-jeu")) faux = 1;
    }

    // Même empreinte que le jeu : celle de datafile.sdf...
    reseau_sha256_debut(&s);
    f = fopen("datafile.sdf", "rb");
    if(!f) { printf("BOT datafile.sdf introuvable (lancer depuis la racine du depot)\n"); return 2; }
    while((lu = fread(morceau, 1, sizeof(morceau), f)) > 0) reseau_sha256_ajouter(&s, morceau, (unsigned int) lu);
    fclose(f);
    reseau_sha256_fin(&s, empreinte);
    if(faux) empreinte[0] ^= 1;

    if(sortie) { csv = fopen(sortie, "w"); if(csv) fprintf(csv, "ms,pas,place,x,y,z,action\n"); }
    if(!transport_demarrer() || !transport_client(adresse, (unsigned short) port)) { printf("BOT connexion impossible\n"); return 2; }
    debut = ms();
    srand(debut);
    while(ms() - debut < (unsigned int) duree * 1000)
    {
        while(transport_attendre(&e))
        {
            if(e.type == TRANSPORT_DECONNEXION) { printf("BOT deconnecte par le serveur\n"); goto fin; }
            if(e.type != TRANSPORT_MESSAGE || e.taille < 1) continue;
            if(e.donnees[0] == MSG_DEFI && e.taille == 19)
            {
                memset(message, 0, 84);
                message[0] = MSG_BONJOUR;
                e16(message+1, l16(e.donnees+1));
                memcpy(message+3, empreinte, 32);
                reseau_sha256_debut(&s);
                reseau_sha256_ajouter(&s, e.donnees+3, 16);
                reseau_sha256_ajouter(&s, (unsigned char*) mot, (unsigned int) strlen(mot));
                reseau_sha256_fin(&s, message+35);
                message[67] = (unsigned char) classe;
                memcpy(message+68, nom, strlen(nom));
                transport_envoyer(0, TRANSPORT_CANAL_GARANTI, message, 84);
                etat = 1;
            }
            else if(e.donnees[0] == MSG_REFUS && e.taille == 2) { refus = e.donnees[1]; printf("BOT refuse, raison %d\n", refus); }
            else if(e.donnees[0] == MSG_BIENVENUE && e.taille == 8) { place = e.donnees[1]; etat = 2; printf("BOT accepte : place %d, graine %u, salle %u\n", place+1, l32(e.donnees+2), l16(e.donnees+6)); }
            else if(e.donnees[0] == MSG_ARRIVEE && e.taille == 19) { arrivees++; printf("BOT arrivee du joueur %d (%.16s)\n", e.donnees[1]+1, (char*) e.donnees+3); }
            else if(e.donnees[0] == MSG_DEPART && e.taille == 2) { printf("BOT depart du joueur %d\n", e.donnees[1]+1); }
            else if(e.donnees[0] == MSG_ETAT && e.taille >= 6 && e.taille == 6 + e.donnees[5]*18)
            {
                etats++;
                if(!premier_etat) premier_etat = ms();
                dernier_etat = ms();
                for(i = 0; i < e.donnees[5]; i++)
                {
                    const unsigned char* h = e.donnees + 6 + i*18;
                    int p = h[0] & 3;
                    float x = lf(h+1), y = lf(h+5);
                    if(p == place && attend_virage && vu[p])
                    {
                        // Retard entre la touche et le mouvement vu : le premier pas dans la nouvelle direction...
                        float dx = x - dernier_xy[p][0], dy = y - dernier_xy[p][1], n = sqrtf(dx*dx + dy*dy);
                        if(n > 0.05f && (dx*direction[cote_courant][0] + dy*direction[cote_courant][1]) > 0.7f * n)
                        {
                            unsigned int retard = ms() - heure_virage;
                            attend_virage = 0;
                            virages++;
                            total_retard += retard;
                            if(retard > max_retard) max_retard = retard;
                        }
                    }
                    if(!vu[p]) { vu[p] = 1; premier_xy[p][0] = x; premier_xy[p][1] = y; chemin[p] = 0.0f; }
                    else chemin[p] += sqrtf((x-dernier_xy[p][0])*(x-dernier_xy[p][0]) + (y-dernier_xy[p][1])*(y-dernier_xy[p][1]));
                    dernier_xy[p][0] = x; dernier_xy[p][1] = y;
                    if(csv) fprintf(csv, "%u,%u,%d,%.3f,%.3f,%.3f,%d\n", ms()-debut, l32(e.donnees+1), p+1, x, y, lf(h+9), h[15]);
                }
            }
        }
        if(etat == 2 && ms() - dernier_envoi >= 16)
        {
            unsigned int t = ms() - debut;
            int n = 1;
            dernier_envoi = ms();
            memset(message, 0, 17);
            message[0] = MSG_GESTES;
            if(!strcmp(mode, "marche"))
            {
                // Un carré : 2 secondes dans chaque direction, attaque toutes les 3 secondes...
                int cote = (t / 2000) % 4;
                if(cote != cote_courant) { cote_courant = cote; heure_virage = ms(); attend_virage = 1; }
                signed char dx[4] = { 90, 0, -90, 0 }, dy[4] = { 0, 90, 0, -90 };
                message[5] = (unsigned char) dx[cote];
                message[6] = (unsigned char) dy[cote];
                message[7] = (cote == 0) ? 1 : (cote == 1) ? 4 : (cote == 2) ? 2 : 8;
                if((t % 3000) < 20) { appuis[1]++; }
                if((t % 3000) >= 200 && (t % 3000) < 220) { relaches[1]++; }
            }
            if(!strcmp(mode, "rafale")) n = 40;
            for(b = 0; b < n; b++)
            {
                numero++;
                e32(message+1, numero);
                memcpy(message+9, appuis, 4);
                memcpy(message+13, relaches, 4);
                if(!strcmp(mode, "pirate"))
                {
                    // Paquets abîmés : mauvais type, mauvaise taille, valeurs impossibles...
                    int k = rand() % 4;
                    if(k == 0) { message[0] = (unsigned char) (rand() & 255); transport_envoyer(0, TRANSPORT_CANAL_RAPIDE, message, 17); }
                    else if(k == 1) { message[0] = MSG_GESTES; transport_envoyer(0, TRANSPORT_CANAL_RAPIDE, message, 1 + rand() % 60); }
                    else if(k == 2) { message[0] = MSG_GESTES; message[7] = 255; transport_envoyer(0, TRANSPORT_CANAL_RAPIDE, message, 17); }
                    else { message[0] = MSG_BONJOUR; transport_envoyer(0, TRANSPORT_CANAL_GARANTI, message, 84); }
                    message[0] = MSG_GESTES; message[7] = 0;
                }
                else transport_envoyer(0, TRANSPORT_CANAL_RAPIDE, message, 17);
            }
        }
        transport_vider();
        usleep(1000);
    }
fin:
    printf("BOT resultat : mode %s, place %d, refus %d, %d arrivees, %u etats recus (%.1f par seconde)",
           mode, place+1, refus, arrivees, etats, (dernier_etat > premier_etat) ? etats * 1000.0 / (dernier_etat - premier_etat) : 0.0);
    printf(", envoye %.0f o/s, recu %.0f o/s, ping %u ms\n", transport_octets_envoyes() * 1000.0 / (ms()-debut), transport_octets_recus() * 1000.0 / (ms()-debut), transport_ping(0));
    if(virages) printf("BOT retard entre la touche et le mouvement vu : %u ms en moyenne, %u ms au plus, sur %d virages\n", total_retard / virages, max_retard, virages);
    for(i = 0; i < 4; i++)
    {
        if(vu[i]) printf("BOT joueur %d vu : parti de (%.1f, %.1f), arrive a (%.1f, %.1f), chemin parcouru %.1f\n", i+1, premier_xy[i][0], premier_xy[i][1], dernier_xy[i][0], dernier_xy[i][1], chemin[i]);
    }
    if(csv) fclose(csv);
    transport_fermer();
    return 0;
}
