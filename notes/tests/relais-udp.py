#!/usr/bin/env python3
# Relais UDP qui imite une mauvaise connexion, entre les joueurs et le serveur dédié (voir reseau.sh).
# python3 notes/tests/relais-udp.py --ecoute 17860 --serveur 127.0.0.1:17859 --ping 100 --pertes 2 --duree 60
# --ping : aller-retour ajouté, en millisecondes (la moitié dans chaque sens).
# --pertes : pourcentage de paquets jetés, dans chaque sens.  --gigue : écart au hasard, en millisecondes.
import argparse, heapq, random, select, socket, time

p = argparse.ArgumentParser()
p.add_argument("--ecoute", type=int, default=17860)
p.add_argument("--serveur", default="127.0.0.1:17859")
p.add_argument("--ping", type=float, default=100.0)
p.add_argument("--pertes", type=float, default=2.0)
p.add_argument("--gigue", type=float, default=0.0)
p.add_argument("--duree", type=float, default=60.0)
a = p.parse_args()
hote, port = a.serveur.rsplit(":", 1)
serveur = (hote, int(port))

ecoute = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
ecoute.bind(("127.0.0.1", a.ecoute))
vers_serveur = {}      # adresse du joueur -> prise vers le serveur
joueur_de = {}         # prise -> adresse du joueur
file = []              # (heure d'envoi, numéro, prise, données, destination)
numero = 0
compte = {"recus": 0, "jetes": 0}
fin = time.time() + a.duree

def retarder(prise, donnees, destination):
    global numero
    compte["recus"] += 1
    if random.random() * 100.0 < a.pertes:
        compte["jetes"] += 1
        return
    delai = a.ping / 2000.0 + random.uniform(-a.gigue, a.gigue) / 1000.0
    numero += 1
    heapq.heappush(file, (time.time() + max(0.0, delai), numero, prise, donnees, destination))

while time.time() < fin:
    attente = 0.005
    if file:
        attente = max(0.0, min(attente, file[0][0] - time.time()))
    prets, _, _ = select.select([ecoute] + list(joueur_de.keys()), [], [], attente)
    for prise in prets:
        donnees, adresse = prise.recvfrom(65536)
        if prise is ecoute:
            if adresse not in vers_serveur:
                s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                s.bind(("127.0.0.1", 0))
                vers_serveur[adresse] = s
                joueur_de[s] = adresse
            retarder(vers_serveur[adresse], donnees, serveur)
        else:
            retarder(ecoute, donnees, joueur_de[prise])
    while file and file[0][0] <= time.time():
        _, _, prise, donnees, destination = heapq.heappop(file)
        prise.sendto(donnees, destination)
print("RELAIS %d paquets, %d jetes (%.1f %%), ping ajoute %.0f ms" % (compte["recus"], compte["jetes"], 100.0 * compte["jetes"] / max(1, compte["recus"]), a.ping))
