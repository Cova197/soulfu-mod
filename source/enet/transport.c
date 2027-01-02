// Transport réseau de SoulFu : la seule partie du jeu qui parle à ENet.
// Voir source/transport.h.  Compilé à part de source/soulfu.c (voir les Makefile).
#include <string.h>
#include "enet/enet.h"
#include "transport.h"

static ENetHost* hote = NULL;
static ENetPeer* pairs[64];
static int nombre_pairs = 0;
static ENetPacket* paquet_en_cours = NULL;
static int demarre = 0;

int transport_demarrer(void)
{
    if(demarre) return 1;
    if(enet_initialize() != 0) return 0;
    demarre = 1;
    return 1;
}

static void transport_regler(void)
{
    // Chaque paquet porte une somme de contrôle : un paquet abîmé en route est jeté...
    hote->checksum = enet_crc32;
    // ...et un message plus gros que prévu aussi, comme trop de données en attente (attaque par remplissage)
    hote->maximumPacketSize = TRANSPORT_TAILLE_MAX;
    hote->maximumWaitingData = TRANSPORT_TAILLE_MAX * 64;
}

int transport_serveur(unsigned short port, int max_pairs)
{
    ENetAddress adresse;
    if(!demarre || hote || max_pairs < 1 || max_pairs > 64) return 0;
    memset(pairs, 0, sizeof(pairs));
    adresse.host = ENET_HOST_ANY;
    adresse.port = port;
    hote = enet_host_create(&adresse, (size_t) max_pairs, TRANSPORT_CANAUX, 0, 0);
    if(!hote) return 0;
    nombre_pairs = max_pairs;
    transport_regler();
    return 1;
}

int transport_client(const char* nom, unsigned short port)
{
    ENetAddress adresse;
    if(!demarre || hote) return 0;
    memset(pairs, 0, sizeof(pairs));
    if(enet_address_set_host(&adresse, nom) != 0) return 0;
    adresse.port = port;
    hote = enet_host_create(NULL, 1, TRANSPORT_CANAUX, 0, 0);
    if(!hote) return 0;
    nombre_pairs = 1;
    transport_regler();
    pairs[0] = enet_host_connect(hote, &adresse, TRANSPORT_CANAUX, 0);
    if(!pairs[0])
    {
        enet_host_destroy(hote);
        hote = NULL;
        return 0;
    }
    pairs[0]->data = (void*) 0;
    return 1;
}

static int transport_numero(ENetPeer* pair)
{
    int i;
    for(i = 0; i < nombre_pairs; i++)
    {
        if(pairs[i] == pair) return i;
    }
    return -1;
}

int transport_attendre(TRANSPORT_EVENEMENT* evenement)
{
    ENetEvent e;
    int i;
    if(paquet_en_cours)
    {
        enet_packet_destroy(paquet_en_cours);
        paquet_en_cours = NULL;
    }
    evenement->type = TRANSPORT_RIEN;
    evenement->pair = -1;
    evenement->canal = 0;
    evenement->donnees = NULL;
    evenement->taille = 0;
    if(!hote) return 0;
    while(enet_host_service(hote, &e, 0) > 0)
    {
        switch(e.type)
        {
            case ENET_EVENT_TYPE_CONNECT:
                i = transport_numero(e.peer);
                if(i < 0)
                {
                    for(i = 0; i < nombre_pairs; i++)
                    {
                        if(pairs[i] == NULL) break;
                    }
                    if(i >= nombre_pairs)
                    {
                        enet_peer_reset(e.peer);
                        continue;
                    }
                    pairs[i] = e.peer;
                }
                // Coupé si rien n'arrive pendant 10 secondes...
                enet_peer_timeout(e.peer, 0, 5000, 10000);
                evenement->type = TRANSPORT_CONNEXION;
                evenement->pair = i;
                return 1;
            case ENET_EVENT_TYPE_DISCONNECT:
                i = transport_numero(e.peer);
                if(i < 0) continue;
                pairs[i] = NULL;
                evenement->type = TRANSPORT_DECONNEXION;
                evenement->pair = i;
                return 1;
            case ENET_EVENT_TYPE_RECEIVE:
                i = transport_numero(e.peer);
                if(i < 0)
                {
                    enet_packet_destroy(e.packet);
                    continue;
                }
                paquet_en_cours = e.packet;
                evenement->type = TRANSPORT_MESSAGE;
                evenement->pair = i;
                evenement->canal = e.channelID;
                evenement->donnees = e.packet->data;
                evenement->taille = (int) e.packet->dataLength;
                return 1;
            default:
                break;
        }
    }
    return 0;
}

int transport_envoyer(int pair, int canal, const void* donnees, int taille)
{
    ENetPacket* paquet;
    if(!hote || pair < 0 || pair >= nombre_pairs || !pairs[pair]) return 0;
    if(taille <= 0 || taille > TRANSPORT_TAILLE_MAX) return 0;
    if(pairs[pair]->state != ENET_PEER_STATE_CONNECTED) return 0;
    paquet = enet_packet_create(donnees, (size_t) taille, (canal == TRANSPORT_CANAL_GARANTI) ? ENET_PACKET_FLAG_RELIABLE : 0);
    if(!paquet) return 0;
    if(enet_peer_send(pairs[pair], (enet_uint8) canal, paquet) != 0)
    {
        enet_packet_destroy(paquet);
        return 0;
    }
    return 1;
}

void transport_vider(void)
{
    if(hote) enet_host_flush(hote);
}

void transport_couper(int pair, int tout_de_suite)
{
    if(!hote || pair < 0 || pair >= nombre_pairs || !pairs[pair]) return;
    if(tout_de_suite)
    {
        enet_peer_reset(pairs[pair]);
        pairs[pair] = NULL;
    }
    else
    {
        // Les messages garantis en attente (un refus, par exemple) partent d'abord...
        enet_peer_disconnect_later(pairs[pair], 0);
    }
}

unsigned int transport_octets_envoyes(void) { return hote ? (unsigned int) hote->totalSentData : 0; }
unsigned int transport_octets_recus(void)   { return hote ? (unsigned int) hote->totalReceivedData : 0; }

unsigned int transport_ping(int pair)
{
    if(!hote || pair < 0 || pair >= nombre_pairs || !pairs[pair]) return 0;
    return (unsigned int) pairs[pair]->roundTripTime;
}

unsigned int transport_pertes(int pair)
{
    if(!hote || pair < 0 || pair >= nombre_pairs || !pairs[pair]) return 0;
    return (unsigned int) pairs[pair]->packetLoss;
}

void transport_adresse(int pair, char* texte, int taille)
{
    if(taille <= 0) return;
    texte[0] = 0;
    if(!hote || pair < 0 || pair >= nombre_pairs || !pairs[pair]) return;
    if(enet_address_get_host_ip(&pairs[pair]->address, texte, (size_t) taille) != 0) texte[0] = 0;
}

void transport_fermer(void)
{
    int i;
    if(paquet_en_cours)
    {
        enet_packet_destroy(paquet_en_cours);
        paquet_en_cours = NULL;
    }
    if(hote)
    {
        for(i = 0; i < nombre_pairs; i++)
        {
            if(pairs[i]) enet_peer_disconnect_now(pairs[i], 0);
        }
        enet_host_flush(hote);
        enet_host_destroy(hote);
        hote = NULL;
    }
    if(demarre)
    {
        enet_deinitialize();
        demarre = 0;
    }
}
