# Wokwi – CAN Smart Cooling: banc fonctionnel

Ouvrir https://wokwi.com/projects/new/arduino-uno puis remplacer sketch.ino et diagram.json par les fichiers de ce dossier. Dans Library Manager, ajouter **Adafruit BMP085 Library** (et ses dépendances proposées). Démarrer avec Play. Enregistrer avec Save si souhaité.

## Périmètre
Wokwi en ligne exécute un seul microcontrôleur. Le code contient deux nœuds logiques (encode/receive) et un canal CAN émulé, non un réseau CAN physique ni un MCP2515. Le BMP180 remplace le LM75 pour conserver une acquisition I²C interactive. La LED bleue représente la commande du ventilateur, pas sa rotation. Le débit 500 kbit/s et l'arbitrage CAN ne sont pas simulés. UART 9600, trame logique 0x100 / DLC 3, int16 signé ×10 little endian et validité.
Le préfixe SIM est volontairement incompatible avec l'entrée matérielle du dashboard: aucune confusion avec des données physiques. 

## Utilisation
- Cliquez sur le BMP180 pour régler la température.
- Interrupteur gauche (loss, D2) : gauche normal, droite perte de trames.
- Interrupteur droit (sensor, D3) : gauche normal, droite défaut capteur.
- LED verte : normal ; jaune : refroidissement ; rouge : défaut ou surchauffe ; bleue : commande ventilateur.
- Moniteur série : événements, température et trames JSON préfixées SIM.

## Recette à exécuter (résultats attendus)
| Action | Résultat |
|---|---|
| 25°C, interrupteurs à gauche | Verte, bleu OFF |
| 33°C | Jaune, bleu ON |
| Retour 29°C | Jaune, bleu ON |
| 28°C | Verte, bleu OFF |
| 45°C | Rouge, bleu ON |
| À 25°C, loss à droite >3s depuis dernière mesure valide | CAN_TIMEOUT, rouge + bleu |
| loss à gauche, 25°C | NORMAL |
| sensor à droite | SENSOR_FAULT, rouge + bleu |
| sensor à gauche, 25°C | NORMAL |

Pour les seuils exacts, vérifier la température décodée affichée (résolution 0,1°C). Capturer l'écran Wokwi et le moniteur série lors de chaque test. Les résultats du TP3 restent la validation préliminaire du matériel CAN. Exécution Wokwi et validation physique à effectuer; ne pas présenter cette recette comme résultats mesurés.

Sources : https://docs.wokwi.com/faq ; https://docs.wokwi.com/parts/board-bmp180 .
