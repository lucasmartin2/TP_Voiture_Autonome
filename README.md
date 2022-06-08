Auteurs : BRASSAC Jordan, CHRETIEN Paul, MARTIN Lucas  
# Liste des fonctionnalités  
## 1. Piloter la voiture du simulateur à l'aide d'un volant et des pédales  

1.a. Pilotage de la voiture à partir d'un seul PC, le volant étant branché en USB et la communication se faisant au travers d'un vcan.   

Dans un premier temps nous avons permis le contrôle de la voiture du simulateur via le kit volant/pédalier relié directement au pc en transmettant au travers d'un can virtuel les données lues sur le port USB.  

1.b. Pilotage de la voiture depuis un autre PC envoyant les informations par un can physique entre les deux ordinateurs.  

Dans un second temps à l'aide d'un can physique, on a pu piloté la voiture du simulateur à distance depuis un autre PC en envoyant les données transmises par le kit/volant pédalier jusqu'a ce simulateur.  

## 2. Faire le pilotage automatique de la voiture à partir de la maquette physique depuis un STM32  

2.a. Prise en mains et premier tests   

Découverte des différentes fonctionnalités fournies par la STM32 et réalisation des premier tests afin de mieux appréhender cette carte.  

2.b. Début de la mise en place de l'autonomie de la voiture   

Nous avons commencé à implémenter les fonctions néccéssaires au déplacement autonomes de la voiture (récupérations des données des capteurs, algorithme du comportement de la voiture suivant son environnement, envoyer des consignes à la voiture...).

2.c. Autonomie totale de la voiture

La voiture peut désormais rester sur la droite de la route et faire des tours de manière autonome, en activant ses clignotants et gérant sa vitesse en fonction des passages piétons, cédez le passage et STOP qu'elle détecte dans ces capteurs.

## 3. Faire tourner le volant tout seul lorsque la voiture roule dans le simulateur  

Nous avons réussi à faire tourner le volant tout seul en fonction du mouvement de la voiture dans le simulateur. Après quelques problèmes, celui-ci est désormais rapide et précis et imite parfaitement les mouvement du véhicule dans avsim2D piloté par le programme de conduite autonome.  


# Architecture du projet

![architecture](architecture.png)

# Vidéo de présentation

Lien de la playlist youtube :   
https://www.youtube.com/watch?v=mxZtnBnt4FQ&list=PLV0rQv6um4COkC4oT7JkIQRmAOxK-9ZOC 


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
- Modifier dans config.yml (venv_SAdT/lib/python3.6/site-packages-avsim2D/config.yml) "ifr.name" avec "can0" 
- Placer dans tmp/avsim2D/ le fichier config.yml  
- Lancer le simulateur avsim2D  

Mise en route pilotage voiture depuis un même PC avec un bus CAN virtuel :

- Set up le vcan :  
  sudo modprobe vcan   
  sudo ip link add dev vcan0 type vcan    
  sudo ip link set up vcan0   
- Aller dans dev/input pour trouver le nom de l'event autorisé
- Mettre le chemin de l'event dans "DEFAULT_DEVICE_NAME"  
- Créer un environnement virtuel pour l'éxécution de avsim2D
- Modifier dans controle_volant_force_feedback.c et dans config.yml (venv_SAdT/lib/python3.6/site-packages-avsim2D/config.yml) "channel" et "ifr.name" avec "vcan0"
- Placer dans tmp/avsim2D/ le fichier config.yml  
- Lancer le simulateur avsim2D dans l'environnement virtuel et controle_force_feedback.c depuis le même PC
- C'est bon vous pouvez conduire 


Mise en route pilotage voiture depuis un 2ème PC au travers d'un bus CAN réel :

- Brancher le CAN reliant les deux ordinateurs  
- Taper la commande "dmesg" dans le terminal pour savoir quel can ( 0 ou 1 la plupart du temps ) a été crée par l'appareil
- Set up le can sur les deux ordinateurs :  
  modprobe can  
  sudo ip link set can0 type can bitrate 125000  
  sudo ip link set up can0  
- Sur le PC1: Aller dans dev/input pour trouver le nom de l'event autorisé 
- Mettre le chemin de l'event dans "DEFAULT_DEVICE_NAME"  
- Sur le PC2: Créer un environnement virtuel pour l'éxécution de avsim2D
- Modifier dans controle_volant_force_feedback.c (PC1) et dans config.yml (PC2)(venv_SAdT/lib/python3.6/site-packages-avsim2D/config.yml) "channel" et "ifr.name" avec "can0" ou "can1"
- Placer dans tmp/avsim2D/ (PC2) le fichier config.yml 
- Lancer le simulateur avsim2D dans l'environnement virtuel du PC2 et controle_force_feedback.c depuis le PC1





