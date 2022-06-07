Auteurs : BRASSAC Jordan, CHRETIEN Paul, MARTIN Lucas  
# Liste des fonctionnalités  
## 1. Piloter la voiture du simulateur à l'aide d'un volant et des pédales  

1.a. Pilotage de la voiture à partir d'un seul PC, le volant étant branché en USB et la communication se faisant par vcan.   

Dans un premier temps nous avons permis le contrôle de la voiture du simulateur via le kit volant/pédalier relié directement au pc en transmettant au travers d'un can virtuel les données lues sur le port USB.  

1.b. Pilotage de la voiture depuis un autre PC envoyant les informations par un can physique entre les deux ordinateurs.  

Dans un second temps à l'aide d'un can physique, on a pu piloté la voiture du simulateur à distance depuis un autre PC en envoyant les données transmises par le kit/volant pédalier jusqu'a ce simulateur.  

## 2. Faire le pilotage automatique de la voiture à partir de la maquette physique depuis un STM32  

2.a. Prise en mains et premier tests   

Découverte des différentes fonctionnalités fournies par la STM32 et réalisation des premier tests afin de mieux appréhender cette carte.  

2.b. Début de la mise en place de l'autonomie de la voiture   

Nous avons commencé à implémenter les fonctions néccéssaires au déplacement autonomes de la voiture (récupérations des données des capteurs, algorithme du comportement de la voiture suivant son environnement, envoyer des consignes à la voiture...).

2.c. Autonomie totale de la voiture

La voiture peut désormais rester sur la droite de la route et faire des tours de manière autonome, en activant ses clignotants et gérant sa vitesse.

# Architecture du projet

![architecture](architecture.png)

# Vidéo de présentation


# Liste des dépendances et pré-requis
# Procédure de mise en route

Mise en route coté STM32 :

- Se placer dans l'environnement virtuel  
- Ouvrir le .project permettant de lancer le projet sur l'IDE stm32Cube  
-  Mettre la carte sous tension et brancher la carte Nucléo en USB au PC  
- Dans stm32CubeIDE cliquer sur le bouton play pour charger le programme dans la carte  
- Dans un terminal entrer les lignes suivantes :   
  sudo slcand -o -s6 -t hw -S 3000000 /dev/serial/by-id/usb-Protofusion_Labs_**************** can0  
  sudo ip link set up can0  
- Placer dans tmp/avsim2D/ le fichier config.yaml  
- Lancer le simulateur avsim2D  

Mise en route volant branché en vcan :

- Set up le vcan :  
  sudo modprobe vcan   
  sudo ip link add dev vcan0 type vcan    
  sudo ip link set up vcan0   
- Aller dans dev/input pour trouver le nom de l'event  
- Mettre le chemin de l'event dans "DEFAULT_DEVICE_NAME"  
- Se placer dans l'environnement virtuel   
- Placer dans tmp/avsim2D/ le fichier config.yml
- 
- Lancer le simulateur avsim2D    


Mise en route liaison entre les deux ordinateurs :

- Se placer dans l'environnement virtuel   
- Placer dans tmp/avsim2D/ le fichier config.yml    
- Lancer avsim2D  
- Brancher le CAN reliant les deux ordinateurs  
- Set up le can sur les deux ordinateurs :  
  modprobe can  
  sudo ip link set can0 type can bitrate 250000  
  sudo ip link set up can0  



