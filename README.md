# STM32 Morse & Hangman Project

**Auteurs :** Abdallah Abdelsadek & Adam Tawfik  
**Plateforme :** STM32 Nucleo + Carte Fille  
**Langage :** C
# Instructions
 1. cloner ce dépôt Git
 2. aller dans le sous-répertoire contenant votre projet
 3. utiliser une des commandes suivantes :
    - make # contruit le projet (et la bibliothèque libopencm3 initialement)
    - make load # ou make flash : envoie le projet sur la carte STM32
    - make gdb # démarre le projet sous gdb (en remote sur la carte)
##  Description
Ce projet implémente trois fonctionnalités principales :
1. **Encodage** : conversion d'une chaîne de caractères en code Morse (affichage via LED tricolore et buzzer).  
2. **Décodage** : saisie du code Morse via boutons poussoirs et traduction automatique en texte.  
3. **Jeu du Pendu (Hangman)** : l'utilisateur devine un mot en entrant les lettres sous forme de code Morse.

##  Fichiers
- `Morse.h` → déclarations des fonctions liées au code Morse  
- `Morse.c` → implémentation des fonctions  
- `main.c` → gestion de la logique et de l'interface STM32  
- `Projet_Système_Embarquée.pdf` → rapport du projet

##  Technologies utilisées
- STM32CubeIDE
- HAL Drivers (GPIO, Timer)
- LED tricolore et buzzer
- Boutons poussoirs utilisateur

##  Auteurs
- Abdallah ABDELSADEK  
- Adam TAWFIK


