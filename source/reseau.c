//    SoulFu Mod : jeu en ligne avec un serveur dédié (étape B, voir notes/technique/serveur.md).
//
//    Le serveur (soulfu-serveur, #ifdef SERVEUR) décide de tout : les joueurs lui envoient leurs
//    touches, il fait bouger leurs héros et leur renvoie les positions.  Le client est le jeu normal,
//    lancé avec --rejoindre : sans cette option, rien ici ne fait quoi que ce soit.
//
//    Deux canaux (source/transport.h, ENet) :
//      rapide  : touches (client -> serveur) et positions (serveur -> clients), un paquet perdu est
//                remplacé par le suivant ;
//      garanti : défi, bonjour, bienvenue, arrivée et départ des joueurs, refus.
//
//    Sécurité : mot de passe par défi (il ne passe jamais en clair), même version obligatoire
//    (protocole et empreinte de datafile.sdf), chaque message reçu est vérifié (type, taille exacte,
//    état du joueur, valeurs possibles, nombre par seconde).

#include "transport.h"

#define RESEAU_VERSION           1      // Changer à chaque modification des messages
#define RESEAU_PORT              17859  // Le port prévu par l'auteur d'origine (network.c)
#define RESEAU_MAX_JOUEURS       MAX_LOCAL_PLAYER
#define RESEAU_NOM               16

// Messages (premier octet)...
#define MSG_DEFI         1      // serveur -> client, garanti : version (2), défi (16)
#define MSG_BIENVENUE    2      // serveur -> client, garanti : place (1), graine (4), salle (2)
#define MSG_ARRIVEE      3      // serveur -> clients, garanti : place (1), classe (1), nom (16)
#define MSG_DEPART       4      // serveur -> clients, garanti : place (1)
#define MSG_REFUS        5      // serveur -> client, garanti : raison (1)
#define MSG_ETAT         6      // serveur -> clients, rapide : pas (4), nombre (1), nombre x héros (18)
#define MSG_BONJOUR      10     // client -> serveur, garanti : version (2), empreinte (32), réponse (32), classe (1), nom (16)
#define MSG_GESTES       11     // client -> serveur, rapide : numéro (4), x (1), y (1), axes (1), tenus (1), appuis (4), relâchés (4)

#define TAILLE_DEFI      19
#define TAILLE_BIENVENUE 8
#define TAILLE_ARRIVEE   19
#define TAILLE_DEPART    2
#define TAILLE_REFUS     2
#define TAILLE_HEROS     18
#define TAILLE_BONJOUR   84
#define TAILLE_GESTES    17

#define REFUS_VERSION     1
#define REFUS_MOT_DE_PASSE 2
#define REFUS_PLEIN       3
#define REFUS_PAQUET      4
#define REFUS_TROP        5

#define GESTES_ECHELLE   90.0f  // Un déplacement de 1.0 est envoyé comme 90 (clavier en diagonale : 1.41, soit 127)

// Champs des personnages (voir datadir/DEFINE.TXT)...
#define PERSO_X       0
#define PERSO_Y       4
#define PERSO_Z       8
#define PERSO_GOTOX   12
#define PERSO_GOTOY   16
#define PERSO_VX      24
#define PERSO_VY      28
#define PERSO_VZ      32
#define PERSO_SPIN    56
#define PERSO_ACTION  65
#define PERSO_AITIMER 176
#define PERSO_FRAME   178

unsigned char reseau_empreinte[32];     // Empreinte de datafile.sdf (même version obligatoire)
unsigned char reseau_empreinte_ok = FALSE;
unsigned int reseau_octets_dernier_rapport[2];


#include "sha256.c"

// Réponse au défi : SHA-256(défi + mot de passe).  Le mot de passe lui-même ne voyage jamais...
static void reseau_reponse(const unsigned char* defi, const char* mot_de_passe, unsigned char* reponse)
{
    RESEAU_SHA256 s;
    reseau_sha256_debut(&s);
    reseau_sha256_ajouter(&s, defi, 16);
    reseau_sha256_ajouter(&s, (const unsigned char*) mot_de_passe, (unsigned int) strlen(mot_de_passe));
    reseau_sha256_fin(&s, reponse);
}

// Compare sans s'arrêter au premier octet différent (le temps ne dit pas où est l'erreur)...
static int reseau_egal(const unsigned char* a, const unsigned char* b, int taille)
{
    unsigned char difference = 0;
    int i;
    for(i = 0; i < taille; i++) difference |= (unsigned char) (a[i] ^ b[i]);
    return difference == 0;
}

// Empreinte de datafile.sdf : le même fichier qu'a ouvert sdf_load()...
static void reseau_calculer_empreinte(void)
{
    RESEAU_SHA256 s;
    unsigned char morceau[4096];
    size_t lu;
    FILE* fichier;
    if(reseau_empreinte_ok) return;
    fichier = fopen(SDF_PATH, "rb");
    if(!fichier) fichier = fopen("datafile.sdf", "rb");
    reseau_sha256_debut(&s);
    if(fichier)
    {
        while((lu = fread(morceau, 1, sizeof(morceau), fichier)) > 0)
        {
            reseau_sha256_ajouter(&s, morceau, (unsigned int) lu);
        }
        fclose(fichier);
    }
    reseau_sha256_fin(&s, reseau_empreinte);
    reseau_empreinte_ok = TRUE;
}

// Nombres au hasard pour les défis : rien de prévisible d'une partie à l'autre...
static unsigned char reseau_graine_hasard[32];
static unsigned int reseau_compteur_hasard = 0;
static void reseau_hasard(unsigned char* sortie, int taille)
{
    RESEAU_SHA256 s;
    unsigned char resultat[32];
    Uint64 horloge;
    FILE* fichier;
    int i;
    if(reseau_compteur_hasard == 0)
    {
        horloge = SDL_GetPerformanceCounter();
        reseau_sha256_debut(&s);
        reseau_sha256_ajouter(&s, (unsigned char*) &horloge, sizeof(horloge));
        i = (int) time(NULL);
        reseau_sha256_ajouter(&s, (unsigned char*) &i, sizeof(i));
        fichier = fopen("/dev/urandom", "rb");
        if(fichier)
        {
            if(fread(resultat, 1, 32, fichier) == 32) reseau_sha256_ajouter(&s, resultat, 32);
            fclose(fichier);
        }
        reseau_sha256_fin(&s, reseau_graine_hasard);
    }
    while(taille > 0)
    {
        reseau_compteur_hasard++;
        horloge = SDL_GetPerformanceCounter();
        reseau_sha256_debut(&s);
        reseau_sha256_ajouter(&s, reseau_graine_hasard, 32);
        reseau_sha256_ajouter(&s, (unsigned char*) &reseau_compteur_hasard, sizeof(reseau_compteur_hasard));
        reseau_sha256_ajouter(&s, (unsigned char*) &horloge, sizeof(horloge));
        reseau_sha256_fin(&s, resultat);
        for(i = 0; i < 32 && taille > 0; i++, taille--) *sortie++ = resultat[i];
    }
}


//-----------------------------------------------------------------------------------------------
// Écriture et lecture des nombres, toujours dans le même ordre (petit boutiste)...
static void reseau_ecrire16(unsigned char* p, unsigned int v) { p[0] = (unsigned char) v; p[1] = (unsigned char) (v >> 8); }
static void reseau_ecrire32(unsigned char* p, unsigned int v) { p[0] = (unsigned char) v; p[1] = (unsigned char) (v >> 8); p[2] = (unsigned char) (v >> 16); p[3] = (unsigned char) (v >> 24); }
static unsigned int reseau_lire16(const unsigned char* p) { return (unsigned int) p[0] | ((unsigned int) p[1] << 8); }
static unsigned int reseau_lire32(const unsigned char* p) { return (unsigned int) p[0] | ((unsigned int) p[1] << 8) | ((unsigned int) p[2] << 16) | ((unsigned int) p[3] << 24); }
static void reseau_ecrire_reel(unsigned char* p, float f) { unsigned int v; memcpy(&v, &f, 4); reseau_ecrire32(p, v); }
static float reseau_lire_reel(const unsigned char* p) { unsigned int v = reseau_lire32(p); float f; memcpy(&f, &v, 4); return f; }

// Un nom reçu ne garde que des lettres, chiffres, espaces et quelques signes...
static void reseau_nettoyer_nom(char* nom, const unsigned char* source)
{
    int i;
    for(i = 0; i < RESEAU_NOM; i++)
    {
        unsigned char c = source[i];
        if(c == 0) break;
        if(!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '\'' || c == '-' || c == '_')) c = '_';
        nom[i] = (char) c;
    }
    nom[i] = 0;
}

// Un héros vu par le réseau : ce que le serveur envoie dans MSG_ETAT...
static int reseau_ecrire_heros(unsigned char* p, int place, unsigned short perso)
{
    unsigned char* data;
    if(perso >= MAX_CHARACTER || !main_character_on[perso]) return 0;
    data = main_character_data[perso];
    p[0] = (unsigned char) place;
    reseau_ecrire_reel(p+1, *((float*) (data+PERSO_X)));
    reseau_ecrire_reel(p+5, *((float*) (data+PERSO_Y)));
    reseau_ecrire_reel(p+9, *((float*) (data+PERSO_Z)));
    reseau_ecrire16(p+13, *((unsigned short*) (data+PERSO_SPIN)));
    p[15] = data[PERSO_ACTION];
    reseau_ecrire16(p+16, *((unsigned short*) (data+PERSO_FRAME)));
    return 1;
}



#ifdef SERVEUR
//===============================================================================================
// Serveur...
#define PLACE_LIBRE          0
#define PLACE_ATTENTE_BONJOUR 1     // Connecté, doit répondre au défi
#define PLACE_ATTENTE_HEROS  2      // Accepté, le script WSERVEUR doit créer son héros
#define PLACE_EN_JEU         3
#define PLACE_PARTI          4      // Déconnecté, le script WSERVEUR doit enlever son héros

#define SERVEUR_DELAI_BONJOUR 5000  // Millisecondes pour répondre au défi
#define SERVEUR_GESTES_PERIMES 500  // Sans nouvelles touches depuis ce temps, le héros s'arrête
#define SERVEUR_MAX_PAQUETS  200    // Messages par seconde et par joueur, au-delà il est coupé
#define SERVEUR_MAX_ERREURS  10     // Messages invalides avant d'être coupé

typedef struct
{
    unsigned char etat;
    unsigned char defi[16];
    unsigned int debut;
    unsigned char classe;
    char nom[RESEAU_NOM+1];
    unsigned short perso;
    unsigned int dernier_numero;
    unsigned char a_des_gestes;
    unsigned char appuis[4];
    unsigned char relaches[4];
    float xy[2];
    unsigned char axe;
    unsigned char tenus;
    unsigned int dernier_geste;
    unsigned int paquets;
    unsigned int seconde;
    unsigned int erreurs;
} SERVEUR_PLACE;

SERVEUR_PLACE serveur_place[RESEAU_MAX_JOUEURS];
unsigned char serveur_reseau_ouvert = FALSE;
unsigned short serveur_port = RESEAU_PORT;
char serveur_mot_de_passe[65] = "";
unsigned int serveur_graine_carte = 0;
unsigned int serveur_messages_recus = 0;
unsigned int serveur_messages_refuses = 0;
float serveur_sans_camera[2] = { 1.0f, 0.0f };   // Les touches arrivent déjà dans le repère de la salle

static void serveur_reseau_args(int argc, char* argv[])
{
    int i;
    for(i = 1; i < argc; i++)
    {
        if(strcmp(argv[i], "--port") == 0 && i+1 < argc)
        {
            i++;
            if(atoi(argv[i]) > 0 && atoi(argv[i]) < 65536) serveur_port = (unsigned short) atoi(argv[i]);
        }
        else if(strcmp(argv[i], "--motdepasse") == 0 && i+1 < argc)
        {
            i++;
            strncpy(serveur_mot_de_passe, argv[i], 64);
            serveur_mot_de_passe[64] = 0;
        }
    }
    // La carte change à chaque partie, et tous les joueurs reçoivent la même graine...
    serveur_graine_carte = (unsigned int) time(NULL) ^ (unsigned int) SDL_GetPerformanceCounter();
}

void serveur_reseau_demarrer(void)
{
    int i;
    repeat(i, RESEAU_MAX_JOUEURS)
    {
        memset(&serveur_place[i], 0, sizeof(SERVEUR_PLACE));
        serveur_place[i].perso = MAX_CHARACTER;
    }
    if(serveur_mot_de_passe[0] == 0)
    {
        printf("SERVEUR reseau ferme : lance-le avec --motdepasse pour que des joueurs puissent le rejoindre\n");
        fflush(stdout);
        return;
    }
    reseau_calculer_empreinte();
    if(!transport_demarrer() || !transport_serveur(serveur_port, RESEAU_MAX_JOUEURS))
    {
        printf("SERVEUR reseau impossible a ouvrir sur le port %u (deja pris ?)\n", (unsigned int) serveur_port);
        fflush(stdout);
        return;
    }
    serveur_reseau_ouvert = TRUE;
    atexit(transport_fermer);
    printf("SERVEUR reseau ouvert : port UDP %u, %d joueurs au plus, version %d\n", (unsigned int) serveur_port, RESEAU_MAX_JOUEURS, RESEAU_VERSION);
    fflush(stdout);
}

static void serveur_envoyer_refus(int place, int raison)
{
    unsigned char message[TAILLE_REFUS];
    message[0] = MSG_REFUS;
    message[1] = (unsigned char) raison;
    transport_envoyer(place, TRANSPORT_CANAL_GARANTI, message, TAILLE_REFUS);
    transport_couper(place, FALSE);
    printf("SERVEUR joueur %d refuse (raison %d)\n", place+1, raison);
    fflush(stdout);
}

static void serveur_envoyer_arrivee(int destinataire, int place)
{
    unsigned char message[TAILLE_ARRIVEE];
    memset(message, 0, sizeof(message));
    message[0] = MSG_ARRIVEE;
    message[1] = (unsigned char) place;
    message[2] = serveur_place[place].classe;
    memcpy(message+3, serveur_place[place].nom, strlen(serveur_place[place].nom));
    transport_envoyer(destinataire, TRANSPORT_CANAL_GARANTI, message, TAILLE_ARRIVEE);
}

static void serveur_lire_bonjour(int place, const unsigned char* d, int taille, int canal)
{
    unsigned char attendu[32];
    SERVEUR_PLACE* p = &serveur_place[place];
    if(canal != TRANSPORT_CANAL_GARANTI || taille != TAILLE_BONJOUR || d[0] != MSG_BONJOUR)
    {
        serveur_envoyer_refus(place, REFUS_PAQUET);
        return;
    }
    if(reseau_lire16(d+1) != RESEAU_VERSION || !reseau_egal(d+3, reseau_empreinte, 32))
    {
        serveur_envoyer_refus(place, REFUS_VERSION);
        return;
    }
    reseau_reponse(p->defi, serveur_mot_de_passe, attendu);
    if(!reseau_egal(d+35, attendu, 32))
    {
        serveur_envoyer_refus(place, REFUS_MOT_DE_PASSE);
        return;
    }
    if(d[67] > 7)
    {
        serveur_envoyer_refus(place, REFUS_PAQUET);
        return;
    }
    // Accepté : le script WSERVEUR crée son héros, puis la bienvenue part...
    p->classe = d[67];
    reseau_nettoyer_nom(p->nom, d+68);
    if(p->nom[0] == 0) snprintf(p->nom, sizeof(p->nom), "Joueur %d", place+1);
    p->etat = PLACE_ATTENTE_HEROS;
    printf("SERVEUR joueur %d accepte (%s, classe %d)\n", place+1, p->nom, (int) p->classe);
    fflush(stdout);
}

static void serveur_lire_gestes(int place, const unsigned char* d, int taille, int canal)
{
    SERVEUR_PLACE* p = &serveur_place[place];
    unsigned int numero;
    if(canal != TRANSPORT_CANAL_RAPIDE || taille != TAILLE_GESTES || (d[7] & 240) || (d[8] & 252))
    {
        p->erreurs++;
        return;
    }
    numero = reseau_lire32(d+1);
    if(p->a_des_gestes && (int) (numero - p->dernier_numero) <= 0) return;    // Vieux paquet, arrivé après un plus récent
    p->xy[X] = ((signed char) d[5]) / GESTES_ECHELLE;
    p->xy[Y] = ((signed char) d[6]) / GESTES_ECHELLE;
    p->axe = d[7];
    p->tenus = d[8];
    if(p->a_des_gestes)
    {
        // Un compteur qui a avancé = le bouton a été appuyé (ou relâché), même si des paquets se sont perdus...
        int b;
        repeat(b, 4)
        {
            if(d[9+b] != p->appuis[b]) player_device_button_pressed[place][b] = TRUE;
            if(d[13+b] != p->relaches[b]) player_device_button_unpressed[place][b] = TRUE;
        }
    }
    memcpy(p->appuis, d+9, 4);
    memcpy(p->relaches, d+13, 4);
    p->dernier_numero = numero;
    p->a_des_gestes = TRUE;
    p->dernier_geste = SDL_GetTicks();
}

void serveur_reseau_service(void)
{
    TRANSPORT_EVENEMENT e;
    unsigned char message[TAILLE_DEFI];
    unsigned int maintenant;
    int i;
    if(!serveur_reseau_ouvert) return;
    maintenant = SDL_GetTicks();
    while(transport_attendre(&e))
    {
        if(e.pair < 0 || e.pair >= RESEAU_MAX_JOUEURS) continue;
        if(e.type == TRANSPORT_CONNEXION)
        {
            memset(&serveur_place[e.pair], 0, sizeof(SERVEUR_PLACE));
            serveur_place[e.pair].perso = MAX_CHARACTER;
            serveur_place[e.pair].etat = PLACE_ATTENTE_BONJOUR;
            serveur_place[e.pair].debut = maintenant;
            serveur_place[e.pair].seconde = maintenant;
            reseau_hasard(serveur_place[e.pair].defi, 16);
            message[0] = MSG_DEFI;
            reseau_ecrire16(message+1, RESEAU_VERSION);
            memcpy(message+3, serveur_place[e.pair].defi, 16);
            transport_envoyer(e.pair, TRANSPORT_CANAL_GARANTI, message, TAILLE_DEFI);
            transport_adresse(e.pair, (char*) message, sizeof(message));
            printf("SERVEUR connexion de %s (place %d)\n", (char*) message, e.pair+1);
            fflush(stdout);
        }
        else if(e.type == TRANSPORT_DECONNEXION)
        {
            SERVEUR_PLACE* p = &serveur_place[e.pair];
            printf("SERVEUR joueur %d parti\n", e.pair+1);
            fflush(stdout);
            if(p->etat == PLACE_EN_JEU)
            {
                unsigned char depart[TAILLE_DEPART];
                p->etat = PLACE_PARTI;
                local_player_character[e.pair] = MAX_CHARACTER;
                player_device_type[e.pair] = PLAYER_DEVICE_NONE;
                depart[0] = MSG_DEPART;
                depart[1] = (unsigned char) e.pair;
                repeat(i, RESEAU_MAX_JOUEURS)
                {
                    if(i != e.pair && serveur_place[i].etat == PLACE_EN_JEU) transport_envoyer(i, TRANSPORT_CANAL_GARANTI, depart, TAILLE_DEPART);
                }
            }
            else
            {
                p->etat = PLACE_LIBRE;
            }
        }
        else if(e.type == TRANSPORT_MESSAGE)
        {
            SERVEUR_PLACE* p = &serveur_place[e.pair];
            serveur_messages_recus++;
            // Trop de messages d'un coup : coupé, pour ne pas ralentir la partie des autres...
            if(maintenant - p->seconde >= 1000)
            {
                p->seconde = maintenant;
                p->paquets = 0;
            }
            p->paquets++;
            if(p->paquets > SERVEUR_MAX_PAQUETS)
            {
                serveur_messages_refuses++;
                if(p->etat != PLACE_PARTI && p->etat != PLACE_LIBRE) serveur_envoyer_refus(e.pair, REFUS_TROP);
                continue;
            }
            if(e.taille < 1)
            {
                p->erreurs++;
            }
            else if(p->etat == PLACE_ATTENTE_BONJOUR)
            {
                serveur_lire_bonjour(e.pair, e.donnees, e.taille, e.canal);
            }
            else if(p->etat == PLACE_EN_JEU && e.donnees[0] == MSG_GESTES)
            {
                serveur_lire_gestes(e.pair, e.donnees, e.taille, e.canal);
            }
            else
            {
                p->erreurs++;
            }
            if(p->erreurs > SERVEUR_MAX_ERREURS && p->etat != PLACE_LIBRE && p->etat != PLACE_PARTI)
            {
                serveur_messages_refuses++;
                serveur_envoyer_refus(e.pair, REFUS_PAQUET);
                p->erreurs = 0;
            }
        }
    }


    // Délais, et touches des joueurs pour la prochaine image du jeu...
    repeat(i, RESEAU_MAX_JOUEURS)
    {
        SERVEUR_PLACE* p = &serveur_place[i];
        if(p->etat == PLACE_ATTENTE_BONJOUR && maintenant - p->debut > SERVEUR_DELAI_BONJOUR)
        {
            printf("SERVEUR joueur %d : pas de reponse au defi\n", i+1);
            fflush(stdout);
            transport_couper(i, TRUE);
            p->etat = PLACE_LIBRE;
        }
        if(p->etat == PLACE_EN_JEU)
        {
            if(!p->a_des_gestes || maintenant - p->dernier_geste > SERVEUR_GESTES_PERIMES)
            {
                p->xy[X] = 0.0f;
                p->xy[Y] = 0.0f;
                p->tenus = 0;
            }
            player_device_xy[i][X] = p->xy[X];
            player_device_xy[i][Y] = p->xy[Y];
            player_device_sprint[i] = (p->tenus & 1) ? TRUE : FALSE;
            player_device_grab[i] = (p->tenus & 2) ? TRUE : FALSE;
        }
    }
    transport_vider();
}

// Dans character_local_player_control() : les touches d'un joueur en ligne sont déjà dans le repère de la salle...
unsigned char serveur_joueur_en_ligne(int joueur)
{
    return serveur_reseau_ouvert && joueur >= 0 && joueur < RESEAU_MAX_JOUEURS && serveur_place[joueur].etat == PLACE_EN_JEU;
}

unsigned char serveur_axe_en_ligne(int joueur)
{
    return serveur_place[joueur & (RESEAU_MAX_JOUEURS-1)].axe & 15;
}

// Après chaque pas du jeu : les positions, un pas sur deux (31 fois par seconde)...
void serveur_reseau_apres_pas(void)
{
    unsigned char message[6 + TAILLE_HEROS*RESEAU_MAX_JOUEURS];
    int i, nombre, taille;
    if(!serveur_reseau_ouvert || (main_game_frame & 1)) return;
    nombre = 0;
    taille = 6;
    repeat(i, RESEAU_MAX_JOUEURS)
    {
        if(serveur_place[i].etat == PLACE_EN_JEU)
        {
            if(reseau_ecrire_heros(message+taille, i, serveur_place[i].perso))
            {
                taille += TAILLE_HEROS;
                nombre++;
            }
        }
    }
    if(nombre == 0) return;
    message[0] = MSG_ETAT;
    reseau_ecrire32(message+1, main_game_frame);
    message[5] = (unsigned char) nombre;
    repeat(i, RESEAU_MAX_JOUEURS)
    {
        if(serveur_place[i].etat == PLACE_EN_JEU) transport_envoyer(i, TRANSPORT_CANAL_RAPIDE, message, taille);
    }
}

// SYS_SERVEUR, lu par le script WSERVEUR...
intptr_t serveur_reseau_get(int j, int k)
{
    int i;
    switch(k)
    {
        case 2:
            // Une place qui attend son héros, ou -1...
            repeat(i, RESEAU_MAX_JOUEURS)
            {
                if(serveur_place[i].etat == PLACE_ATTENTE_HEROS) return i;
            }
            return -1;
        case 3:
            return serveur_place[j & (RESEAU_MAX_JOUEURS-1)].classe;
        case 5:
            return (int) serveur_graine_carte;
        case 6:
            // Le héros d'un joueur parti, à enlever, ou -1...
            repeat(i, RESEAU_MAX_JOUEURS)
            {
                if(serveur_place[i].etat == PLACE_PARTI) return i;
            }
            return -1;
        case 7:
            return (intptr_t) serveur_place[j & (RESEAU_MAX_JOUEURS-1)].nom;
        case 8:
            return serveur_place[j & (RESEAU_MAX_JOUEURS-1)].perso;
    }
    return 0;
}

// SYS_SERVEUR, écrit par le script WSERVEUR...
void serveur_reseau_set(int j, int k, int m)
{
    unsigned char message[TAILLE_BIENVENUE];
    SERVEUR_PLACE* p;
    int i;
    if(j < 0 || j >= RESEAU_MAX_JOUEURS) return;
    p = &serveur_place[j];
    if(k == 4 && p->etat == PLACE_ATTENTE_HEROS)
    {
        // Le héros est créé : le joueur le commande comme un joueur local, avec les touches reçues...
        if(m < 0 || m >= MAX_CHARACTER)
        {
            serveur_envoyer_refus(j, REFUS_PLEIN);
            p->etat = PLACE_LIBRE;
            return;
        }
        p->perso = (unsigned short) m;
        p->etat = PLACE_EN_JEU;
        local_player_character[j] = (unsigned short) m;
        player_device_type[j] = PLAYER_DEVICE_KEYBOARD;   // Aucune touche du serveur ne lui est donnée : seules les touches reçues comptent
        player_device_controls_active[j] = TRUE;
        message[0] = MSG_BIENVENUE;
        message[1] = (unsigned char) j;
        reseau_ecrire32(message+2, serveur_graine_carte);
        reseau_ecrire16(message+6, map_current_room);
        transport_envoyer(j, TRANSPORT_CANAL_GARANTI, message, TAILLE_BIENVENUE);
        repeat(i, RESEAU_MAX_JOUEURS)
        {
            if(serveur_place[i].etat == PLACE_EN_JEU)
            {
                serveur_envoyer_arrivee(j, i);
                if(i != j) serveur_envoyer_arrivee(i, j);
            }
        }
        printf("SERVEUR joueur %d en jeu (personnage %d)\n", j+1, m);
        fflush(stdout);
    }
    if(k == 6 && p->etat == PLACE_PARTI)
    {
        // Le script a enlevé son héros : la place est libre...
        p->etat = PLACE_LIBRE;
        p->perso = MAX_CHARACTER;
    }
}

// Pour le rapport de serveur.c...
void serveur_reseau_rapport(unsigned int millisecondes)
{
    unsigned int envoye, recu, joueurs;
    int i;
    if(!serveur_reseau_ouvert || millisecondes == 0) return;
    envoye = transport_octets_envoyes();
    recu = transport_octets_recus();
    joueurs = 0;
    repeat(i, RESEAU_MAX_JOUEURS)
    {
        if(serveur_place[i].etat == PLACE_EN_JEU) joueurs++;
    }
    printf("SERVEUR reseau : %u joueurs, envoye %.0f o/s, recu %.0f o/s", joueurs,
           (envoye - reseau_octets_dernier_rapport[0]) * 1000.0 / millisecondes,
           (recu - reseau_octets_dernier_rapport[1]) * 1000.0 / millisecondes);
    repeat(i, RESEAU_MAX_JOUEURS)
    {
        if(serveur_place[i].etat == PLACE_EN_JEU) printf(", joueur %d : ping %u ms, pertes %.1f %%", i+1, transport_ping(i), transport_pertes(i) * 100.0 / 65536.0);
    }
    if(serveur_messages_refuses) printf(", %u messages refuses", serveur_messages_refuses);
    printf("\n");
    reseau_octets_dernier_rapport[0] = envoye;
    reseau_octets_dernier_rapport[1] = recu;
}

#else
//===============================================================================================
// Client : le jeu normal, lancé avec --rejoindre...
#define CLIENT_CONNEXION      1     // En attente du défi
#define CLIENT_ATTENTE        2     // Bonjour envoyé, en attente de la bienvenue
#define CLIENT_PRET           3     // Bienvenue reçue : le script WRESEAU doit lancer la partie
#define CLIENT_EN_JEU         4
#define CLIENT_ERREUR         5     // Refusé, ou connexion perdue

#define HEROS_ABSENT          0
#define HEROS_A_CREER         1     // Annoncé par le serveur, le script WRESEAU doit le créer
#define HEROS_PRESENT         2
#define HEROS_A_ENLEVER       3     // Parti, le script WRESEAU doit l'enlever

typedef struct
{
    unsigned char etat;
    unsigned char classe;
    char nom[RESEAU_NOM+1];
    unsigned short perso;
    unsigned char a_une_position;
    unsigned char nouvelle_pose;
    float cible[3];
    unsigned short spin;
    unsigned char action;
    unsigned short frame;
} CLIENT_HEROS;

unsigned char reseau_client_actif = FALSE;
unsigned char reseau_client_etat = 0;
char reseau_client_adresse[128] = "";
unsigned short reseau_client_port = RESEAU_PORT;
char reseau_client_mot_de_passe[65] = "";
unsigned char reseau_client_classe = 0;
char reseau_client_nom[RESEAU_NOM+1] = "";
char reseau_client_message[128] = "";
unsigned char reseau_client_place = 0;
unsigned int reseau_client_graine = 0;
unsigned short reseau_client_salle = 0;
unsigned int reseau_client_numero = 0;
unsigned int reseau_client_dernier_pas = 0;
unsigned int reseau_client_dernier_envoi = 0;
unsigned char reseau_client_appuis[4];
unsigned char reseau_client_relaches[4];
unsigned int reseau_client_debut = 0;
unsigned int reseau_client_etats_recus = 0;
CLIENT_HEROS reseau_client_heros[RESEAU_MAX_JOUEURS];

static void reseau_client_erreur(const char* francais, const char* anglais)
{
    reseau_client_etat = CLIENT_ERREUR;
    strncpy(reseau_client_message, (user_language == 1) ? francais : anglais, sizeof(reseau_client_message)-1);
    reseau_client_message[sizeof(reseau_client_message)-1] = 0;
    log_message("INFO:   Reseau : %s", reseau_client_message);
}

void reseau_client_args(int argc, char* argv[])
{
    int i;
    char* deux_points;
    for(i = 1; i < argc; i++)
    {
        if(strcmp(argv[i], "--rejoindre") == 0 && i+1 < argc)
        {
            i++;
            strncpy(reseau_client_adresse, argv[i], sizeof(reseau_client_adresse)-1);
            deux_points = strrchr(reseau_client_adresse, ':');
            if(deux_points)
            {
                *deux_points = 0;
                if(atoi(deux_points+1) > 0 && atoi(deux_points+1) < 65536) reseau_client_port = (unsigned short) atoi(deux_points+1);
            }
            reseau_client_actif = TRUE;
        }
        else if(strcmp(argv[i], "--motdepasse") == 0 && i+1 < argc)
        {
            i++;
            strncpy(reseau_client_mot_de_passe, argv[i], 64);
        }
        else if(strcmp(argv[i], "--classe") == 0 && i+1 < argc)
        {
            i++;
            if(atoi(argv[i]) >= 0 && atoi(argv[i]) <= 7) reseau_client_classe = (unsigned char) atoi(argv[i]);
        }
        else if(strcmp(argv[i], "--nom") == 0 && i+1 < argc)
        {
            i++;
            reseau_nettoyer_nom(reseau_client_nom, (const unsigned char*) argv[i]);
        }
    }
}

static void reseau_client_demarrer(void)
{
    int i;
    repeat(i, RESEAU_MAX_JOUEURS)
    {
        memset(&reseau_client_heros[i], 0, sizeof(CLIENT_HEROS));
        reseau_client_heros[i].perso = MAX_CHARACTER;
    }
    reseau_calculer_empreinte();
    reseau_client_debut = SDL_GetTicks();
    reseau_client_etat = CLIENT_CONNEXION;
    if(!transport_demarrer() || !transport_client(reseau_client_adresse, reseau_client_port))
    {
        reseau_client_erreur("Adresse du serveur introuvable", "Server address not found");
        return;
    }
    atexit(transport_fermer);
    log_message("INFO:   Reseau : connexion a %s, port %u", reseau_client_adresse, (unsigned int) reseau_client_port);
}

static void reseau_client_lire(const unsigned char* d, int taille, int canal)
{
    unsigned char message[TAILLE_BONJOUR];
    int i, nombre, place;
    if(taille < 1) return;
    switch(d[0])
    {
        case MSG_DEFI:
            if(reseau_client_etat != CLIENT_CONNEXION || taille != TAILLE_DEFI || canal != TRANSPORT_CANAL_GARANTI) return;
            if(reseau_lire16(d+1) != RESEAU_VERSION)
            {
                reseau_client_erreur("Le serveur n'a pas la meme version du jeu", "The server has another version of the game");
                transport_couper(0, FALSE);
                return;
            }
            memset(message, 0, sizeof(message));
            message[0] = MSG_BONJOUR;
            reseau_ecrire16(message+1, RESEAU_VERSION);
            memcpy(message+3, reseau_empreinte, 32);
            reseau_reponse(d+3, reseau_client_mot_de_passe, message+35);
            message[67] = reseau_client_classe;
            memcpy(message+68, reseau_client_nom, strlen(reseau_client_nom));
            transport_envoyer(0, TRANSPORT_CANAL_GARANTI, message, TAILLE_BONJOUR);
            reseau_client_etat = CLIENT_ATTENTE;
            break;
        case MSG_REFUS:
            if(taille != TAILLE_REFUS) return;
            if(d[1] == REFUS_VERSION) reseau_client_erreur("Refuse : le serveur n'a pas la meme version du jeu", "Refused: the server has another version of the game");
            else if(d[1] == REFUS_MOT_DE_PASSE) reseau_client_erreur("Refuse : mauvais mot de passe", "Refused: wrong password");
            else if(d[1] == REFUS_PLEIN) reseau_client_erreur("Refuse : la partie est pleine", "Refused: the game is full");
            else reseau_client_erreur("Refuse par le serveur", "Refused by the server");
            break;
        case MSG_BIENVENUE:
            if(reseau_client_etat != CLIENT_ATTENTE || taille != TAILLE_BIENVENUE || canal != TRANSPORT_CANAL_GARANTI || d[1] >= RESEAU_MAX_JOUEURS) return;
            reseau_client_place = d[1];
            reseau_client_graine = reseau_lire32(d+2);
            reseau_client_salle = (unsigned short) reseau_lire16(d+6);
            reseau_client_etat = CLIENT_PRET;
            log_message("INFO:   Reseau : accepte, place %d, salle %d", (int) reseau_client_place + 1, (int) reseau_client_salle);
            break;
        case MSG_ARRIVEE:
            if(taille != TAILLE_ARRIVEE || canal != TRANSPORT_CANAL_GARANTI || d[1] >= RESEAU_MAX_JOUEURS || d[2] > 7) return;
            place = d[1];
            if(reseau_client_heros[place].etat == HEROS_PRESENT || reseau_client_heros[place].etat == HEROS_A_CREER) return;
            reseau_client_heros[place].etat = HEROS_A_CREER;
            reseau_client_heros[place].classe = d[2];
            reseau_nettoyer_nom(reseau_client_heros[place].nom, d+3);
            reseau_client_heros[place].a_une_position = FALSE;
            break;
        case MSG_DEPART:
            if(taille != TAILLE_DEPART || canal != TRANSPORT_CANAL_GARANTI || d[1] >= RESEAU_MAX_JOUEURS) return;
            place = d[1];
            if(reseau_client_heros[place].etat == HEROS_PRESENT) reseau_client_heros[place].etat = HEROS_A_ENLEVER;
            else reseau_client_heros[place].etat = HEROS_ABSENT;
            break;
        case MSG_ETAT:
            if(canal != TRANSPORT_CANAL_RAPIDE || taille < 6) return;
            nombre = d[5];
            if(nombre > RESEAU_MAX_JOUEURS || taille != 6 + nombre*TAILLE_HEROS) return;
            if(reseau_client_etats_recus && (int) (reseau_lire32(d+1) - reseau_client_dernier_pas) <= 0) return;
            reseau_client_dernier_pas = reseau_lire32(d+1);
            reseau_client_etats_recus++;
            repeat(i, nombre)
            {
                const unsigned char* h = d + 6 + i*TAILLE_HEROS;
                CLIENT_HEROS* heros;
                if(h[0] >= RESEAU_MAX_JOUEURS) continue;
                heros = &reseau_client_heros[h[0]];
                heros->cible[X] = reseau_lire_reel(h+1);
                heros->cible[Y] = reseau_lire_reel(h+5);
                heros->cible[Z] = reseau_lire_reel(h+9);
                if(!(heros->cible[X] > -10000.0f && heros->cible[X] < 10000.0f && heros->cible[Y] > -10000.0f && heros->cible[Y] < 10000.0f && heros->cible[Z] > -10000.0f && heros->cible[Z] < 10000.0f))
                {
                    heros->a_une_position = FALSE;     // Pas un vrai nombre : ignoré
                    continue;
                }
                heros->spin = (unsigned short) reseau_lire16(h+13);
                heros->action = h[15];
                heros->frame = (unsigned short) reseau_lire16(h+16);
                heros->a_une_position = TRUE;
                heros->nouvelle_pose = TRUE;
            }
            break;
    }
}

// Les touches du joueur 1, dans le repère de la salle (le serveur n'a pas notre caméra)...
static void reseau_client_envoyer_gestes(void)
{
    unsigned char message[TAILLE_GESTES];
    float* cote;
    float x, y, wx, wy, penche;
    unsigned char axe;
    int b;
    repeat(b, 4)
    {
        if(player_device_button_pressed[0][b]) reseau_client_appuis[b]++;
        if(player_device_button_unpressed[0][b]) reseau_client_relaches[b]++;
        player_device_button_pressed[0][b] = FALSE;
        player_device_button_unpressed[0][b] = FALSE;
    }
    if(reseau_client_etat != CLIENT_EN_JEU) return;
    if(main_game_frame == reseau_client_dernier_envoi) return;    // Au plus une fois par pas du jeu (62,5 par seconde)
    reseau_client_dernier_envoi = main_game_frame;
    x = 0.0f;
    y = 0.0f;
    if(player_device_controls_active[0])
    {
        x = player_device_xy[0][X];
        y = player_device_xy[0][Y];
    }
    cote = split_map_side(split_view_of_player(0));
    wx = (x*cote[X] - y*cote[Y]) * GESTES_ECHELLE;
    wy = (x*cote[Y] + y*cote[X]) * GESTES_ECHELLE;
    if(wx > 127.0f) wx = 127.0f;
    if(wx < -127.0f) wx = -127.0f;
    if(wy > 127.0f) wy = 127.0f;
    if(wy < -127.0f) wy = -127.0f;
    // Même calcul que character_local_player_control()...
    penche = 0.38f * (float) sqrt(x*x + y*y);
    if(penche < 0.10f) penche = 0.10f;
    axe = ((y < -penche) << 3) | ((y > penche) << 2) | ((x < -penche) << 1) | (x > penche);
    reseau_client_numero++;
    message[0] = MSG_GESTES;
    reseau_ecrire32(message+1, reseau_client_numero);
    message[5] = (unsigned char) (signed char) wx;
    message[6] = (unsigned char) (signed char) wy;
    message[7] = axe;
    message[8] = (player_device_sprint[0] ? 1 : 0) | (player_device_grab[0] ? 2 : 0);
    memcpy(message+9, reseau_client_appuis, 4);
    memcpy(message+13, reseau_client_relaches, 4);
    transport_envoyer(0, TRANSPORT_CANAL_RAPIDE, message, TAILLE_GESTES);
}

// À chaque image dessinée, après input_update()...
void reseau_client_service(void)
{
    TRANSPORT_EVENEMENT e;
    if(!reseau_client_actif) return;
    if(reseau_client_etat == 0) reseau_client_demarrer();
    if(reseau_client_etat == CLIENT_ERREUR) return;
    while(transport_attendre(&e))
    {
        if(e.type == TRANSPORT_DECONNEXION)
        {
            if(reseau_client_etat != CLIENT_ERREUR) reseau_client_erreur("Connexion au serveur perdue", "Connection to the server lost");
            return;
        }
        if(e.type == TRANSPORT_MESSAGE) reseau_client_lire(e.donnees, e.taille, e.canal);
        if(reseau_client_etat == CLIENT_ERREUR) return;
    }
    if(reseau_client_etat == CLIENT_CONNEXION && SDL_GetTicks() - reseau_client_debut > 10000)
    {
        reseau_client_erreur("Pas de reponse du serveur", "No answer from the server");
        return;
    }
    reseau_client_envoyer_gestes();
    transport_vider();
}

// À la place de character_local_player_control() : c'est le serveur qui fait bouger les héros...
void reseau_client_avant_pas(void)
{
    int i;
    unsigned char* data;
    repeat(i, RESEAU_MAX_JOUEURS)
    {
        if(reseau_client_heros[i].etat == HEROS_PRESENT && reseau_client_heros[i].perso < MAX_CHARACTER && main_character_on[reseau_client_heros[i].perso])
        {
            data = main_character_data[reseau_client_heros[i].perso];
            *((float*) (data+PERSO_GOTOX)) = *((float*) (data+PERSO_X));
            *((float*) (data+PERSO_GOTOY)) = *((float*) (data+PERSO_Y));
            *((unsigned short*) (data+PERSO_AITIMER)) = 0;
        }
    }
}

// Après les déplacements du jeu : les héros vont où le serveur les voit...
void reseau_client_apres_pas(void)
{
    int i, a;
    float ecart, distance;
    unsigned char* data;
    CLIENT_HEROS* heros;
    repeat(i, RESEAU_MAX_JOUEURS)
    {
        heros = &reseau_client_heros[i];
        if(heros->etat != HEROS_PRESENT || !heros->a_une_position || heros->perso >= MAX_CHARACTER || !main_character_on[heros->perso]) continue;
        data = main_character_data[heros->perso];
        distance = 0.0f;
        repeat(a, 3)
        {
            ecart = heros->cible[a] - *((float*) (data+a*4));
            distance += ecart*ecart;
        }
        repeat(a, 3)
        {
            // Moitié du chemin à chaque pas : le mouvement reste doux entre deux positions reçues,
            // sauf après un saut de plus de 5 (entrée dans la salle, téléportation)...
            if(distance > 25.0f) *((float*) (data+a*4)) = heros->cible[a];
            else *((float*) (data+a*4)) += (heros->cible[a] - *((float*) (data+a*4))) * 0.5f;
        }
        if(distance > 25.0f)
        {
            if(heros->perso < MAX_CHARACTER) smooth_forget_character(heros->perso);
        }
        *((float*) (data+PERSO_GOTOX)) = *((float*) (data+PERSO_X));
        *((float*) (data+PERSO_GOTOY)) = *((float*) (data+PERSO_Y));
        *((float*) (data+PERSO_VX)) = 0.0f;
        *((float*) (data+PERSO_VY)) = 0.0f;
        *((float*) (data+PERSO_VZ)) = 0.0f;
        *((unsigned short*) (data+PERSO_SPIN)) = heros->spin;
        if(heros->nouvelle_pose)
        {
            // Entre deux positions reçues, l'animation avance toute seule...
            data[PERSO_ACTION] = heros->action;
            *((unsigned short*) (data+PERSO_FRAME)) = heros->frame;
            heros->nouvelle_pose = FALSE;
        }
    }
}

// SYS_RESEAU, lu par les scripts WSTART et WRESEAU...
intptr_t reseau_client_get(int j, int k)
{
    int i;
    switch(k)
    {
        case 0:
            return reseau_client_actif ? (reseau_client_etat ? reseau_client_etat : CLIENT_CONNEXION) : 0;
        case 1:
            if(reseau_client_etat == CLIENT_ERREUR) return (intptr_t) reseau_client_message;
            if(reseau_client_etat == CLIENT_ATTENTE) return (intptr_t) ((user_language == 1) ? "Verification du mot de passe..." : "Checking the password...");
            return (intptr_t) ((user_language == 1) ? "Connexion au serveur..." : "Connecting to the server...");
        case 2:
            repeat(i, RESEAU_MAX_JOUEURS)
            {
                if(reseau_client_heros[i].etat == HEROS_A_CREER) return i;
            }
            return -1;
        case 3:
            return reseau_client_heros[j & (RESEAU_MAX_JOUEURS-1)].classe;
        case 5:
            return (int) reseau_client_graine;
        case 6:
            repeat(i, RESEAU_MAX_JOUEURS)
            {
                if(reseau_client_heros[i].etat == HEROS_A_ENLEVER) return i;
            }
            return -1;
        case 7:
            return (intptr_t) reseau_client_heros[j & (RESEAU_MAX_JOUEURS-1)].nom;
        case 8:
            return reseau_client_salle;
        case 10:
            return reseau_client_place;
        case 11:
            return reseau_client_heros[j & (RESEAU_MAX_JOUEURS-1)].perso;
    }
    return 0;
}

// SYS_RESEAU, écrit par le script WRESEAU...
void reseau_client_set(int j, int k, int m)
{
    if(k == 9 && reseau_client_etat == CLIENT_PRET)
    {
        reseau_client_etat = CLIENT_EN_JEU;   // La salle est chargée
        return;
    }
    if(j < 0 || j >= RESEAU_MAX_JOUEURS) return;
    if(k == 4 && reseau_client_heros[j].etat == HEROS_A_CREER)
    {
        if(m >= 0 && m < MAX_CHARACTER)
        {
            reseau_client_heros[j].perso = (unsigned short) m;
            reseau_client_heros[j].etat = HEROS_PRESENT;
        }
        else
        {
            reseau_client_heros[j].etat = HEROS_ABSENT;
        }
    }
    if(k == 6 && reseau_client_heros[j].etat == HEROS_A_ENLEVER)
    {
        reseau_client_heros[j].etat = HEROS_ABSENT;
        reseau_client_heros[j].perso = MAX_CHARACTER;
    }
}

#endif
