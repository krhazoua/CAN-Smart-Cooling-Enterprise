# CAN Smart Cooling — Industrial Control Center v2.0

Interface de supervision industrielle, édition blanche et bleue. Projet ENSAM Casablanca / MSEI / Bus de Terrain et RSF.

## Démarrage
Ouvrir `index.html` pour le mode simulation. Pour le matériel, lancer `python -m http.server 8000` depuis ce dossier et ouvrir http://localhost:8000 dans Chrome ou Edge. Aucun CDN, compte ou installation de dépendances requis. Hébergement statique possible sur HTTPS (GitHub Pages, Vercel).

## Fonctions
- Vue d’ensemble avec indicateurs, courbe à fenêtre 30/60/120 s, statistiques et six scénarios.
- Analyseur CAN (recherche et filtre de validité), journal filtrable, paramètres nominaux en lecture seule.
- Export Excel `.xlsx` natif avec trois feuilles (Mesures, Événements, Paramètres), CSV des mesures et du journal (séparateur point-virgule), archive JSON et rapport PDF via la boîte d’impression du navigateur (choisir Enregistrer au format PDF).
- Jusqu’à 2 000 trames et 500 événements conservés en mémoire. Les totaux comptabilisent toute la session. Le rapport imprimable reprend les 30 derniers éléments de chaque catégorie. Exporter avant de fermer ou réinitialiser la page.

## Interface Arduino
Le récepteur doit envoyer une ligne JSON par trame (UART 9 600 bauds) :

```json
{"id":"0x100","dlc":3,"data":[69,1,1],"fan":true}
```

Température int16 signée ×10, octet faible d’abord ; `data[2]` : 1 valide / 0 invalide. `fan` indique la commande rapportée, pas une mesure de vitesse. Les lignes non conformes sont ignorées. Une perte USB signifie télémétrie perdue et commande physique inconnue, pas une panne CAN confirmée. La commande et le repli doivent rester autonomes dans le firmware. Le débit CAN affiché est nominal. Le logiciel ne transmet aucune commande matérielle.

## Recette
25 °C → OFF ; 33 °C → ON ; retour à 29 °C → ON ; 28 °C → OFF ; 45 °C → alarme ; perte CAN en simulation → défaut après 3 s ; capteur invalide → défaut ; rétablissement → normal. Les données simulées sont explicitement identifiées dans l’interface et les exports.

Prototype pédagogique, non certifié. Le matériel physique, les exigences de cybersécurité et de disponibilité industrielle restent à valider avant mise en production.
