#!/usr/bin/env python3
"""Vérifie que le compilateur ssc ne retombe pas dans ses anciens pièges.

    python3 notes/tests/essais-ssc.py [ssc/ssc]

Copie datadir et les essais de notes/tests/essais-ssc/ sous /tmp, compile, puis vérifie :
- RETOUR (« return a+5 ») donne le même code que RETOURP (« return (a+5) ») ;
- COSINUS (Cos) donne le même code que COSINUSS (Sin(90.0+...)) ;
- LONGUE (81 morceaux sur une ligne) compile ;
- NOMDEF (variable nommée comme une constante) est refusé avec un message clair.
"""
import os, shutil, subprocess, sys, tempfile
ici = os.path.dirname(os.path.abspath(__file__))
racine = os.path.dirname(os.path.dirname(ici))
ssc = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(racine, 'ssc', 'ssc'))
essais = os.path.join(ici, 'essais-ssc')

def compiler(noms):
    d = tempfile.mkdtemp(prefix='essai-ssc-')
    shutil.copytree(os.path.join(racine, 'datadir'), d, dirs_exist_ok=True)
    for f in os.listdir(d):
        if f.endswith('.RUN'): os.remove(os.path.join(d, f))
    for n in noms: shutil.copy(os.path.join(essais, n + '.SRC'), d)
    r = subprocess.run([ssc, '-c', '-i', d], capture_output=True, text=True, errors='replace')
    code = {n: open(os.path.join(d, n + '.RUN'), 'rb').read() for n in noms if os.path.exists(os.path.join(d, n + '.RUN'))}
    shutil.rmtree(d)
    return r.stdout + r.stderr, code

ok = True
def verifier(titre, bon):
    global ok
    print(('OK    ' if bon else 'ECHEC ') + titre); ok = ok and bon

journal, code = compiler(['RETOUR', 'RETOURP', 'COSINUS', 'COSINUSS', 'LONGUE'])
verifier('aucune erreur sur les scripts du jeu et les essais', 'Error' not in journal)
verifier('« return a+5 » renvoie a+5', code.get('RETOUR') == code.get('RETOURP'))
verifier('Cos(x) = Sin(90.0+x)', code.get('COSINUS') == code.get('COSINUSS'))
verifier('ligne de 81 morceaux compilée', len(code.get('LONGUE', b'')) > 100)
journal, code = compiler(['NOMDEF'])
verifier('variable nommée comme une constante : refusée', 'has the same name as a #define' in journal)
sys.exit(0 if ok else 1)
