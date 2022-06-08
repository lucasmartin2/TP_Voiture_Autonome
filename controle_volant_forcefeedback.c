/*
 * ffcfstress.c
 *
 * Force Feedback: Constant Force Stress Test
 *
 * Copyright (C) 2001 Oliver Hamann
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301 USA.
 */

#include <linux/input.h>
#include <sys/ioctl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <math.h>
#include <net/if.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>

#include <time.h>

#include "bitmaskros.h"
#include <poll.h>//bibliothèque pour le timeout

/* Default values for the options */
#define DEFAULT_DEVICE_NAME "/dev/input/event6"
//Le choix de l'event dépend des autorisations que l'on a sur ceux-ci.
#define DEFAULT_UPDATE_RATE      25.0
#define DEFAULT_MOTION_FREQUENCY  0.1
#define DEFAULT_MOTION_AMPLITUDE  1.0
#define DEFAULT_SPRING_STRENGTH   1.0
#define DEFAULT_AXIS_INDEX          0
#define DEFAULT_AXIS_CODE       ABS_X

static const char* axis_names[] = { "X", "Y", "Z", "RX", "RY", "RZ", "WHEEL" };
static const int axis_codes[] = { ABS_X, ABS_Y, ABS_Z, ABS_RX, ABS_RY, ABS_RZ, ABS_WHEEL };

/* Options */
const char * device_name = DEFAULT_DEVICE_NAME;
double update_rate       = DEFAULT_UPDATE_RATE;
double motion_frequency  = DEFAULT_MOTION_FREQUENCY;
double motion_amplitude  = DEFAULT_MOTION_AMPLITUDE;
double spring_strength   = DEFAULT_SPRING_STRENGTH;
int    axis_index        = DEFAULT_AXIS_INDEX;
int    axis_code         = DEFAULT_AXIS_CODE;
int stop_and_play = 0;  /* Stop-upload-play effects instead of updating */
int autocenter_off = 0; /* switch the autocentering off */


/* Global variables about the initialized device */
int device_handle;
int axis_min, axis_max;
struct ff_effect effect;
char direction;



//Gestion du retour de force
/* Initialize device, create constant force effect */
void init_device()
{
	unsigned char key_bits[1 + KEY_MAX/8/sizeof(unsigned char)];
	unsigned char abs_bits[1 + ABS_MAX/8/sizeof(unsigned char)];
	unsigned char ff_bits[1 + FF_MAX/8/sizeof(unsigned char)];

	struct input_event event;
	struct input_absinfo absinfo;

	/* Open event device with write permission */
	device_handle = open(device_name,O_RDWR|O_NONBLOCK);
	if (device_handle<0) {
		fprintf(stderr,"ERROR: can not open %s (%s) [%s:%d]\n",
		        device_name,strerror(errno),__FILE__,__LINE__);
		exit(1);
	}

	/* Which buttons has the device? */
	memset(key_bits,0,sizeof(key_bits));
	if (ioctl(device_handle,EVIOCGBIT(EV_KEY,sizeof(key_bits)),key_bits)<0) {
		fprintf(stderr,"ERROR: can not get key bits (%s) [%s:%d]\n",
		        strerror(errno),__FILE__,__LINE__);
		exit(1);
	}

	/* Which axes has the device? */
	memset(abs_bits,0,sizeof(abs_bits));
	if (ioctl(device_handle,EVIOCGBIT(EV_ABS,sizeof(abs_bits)),abs_bits)<0) {
		fprintf(stderr,"ERROR: can not get abs bits (%s) [%s:%d]\n",
		        strerror(errno),__FILE__,__LINE__);
		exit(1);
	}

	/* Now get some information about force feedback */
	memset(ff_bits,0,sizeof(ff_bits));
	if (ioctl(device_handle,EVIOCGBIT(EV_FF ,sizeof(ff_bits)),ff_bits)<0) {
		fprintf(stderr,"ERROR: can not get ff bits (%s) [%s:%d]\n",
		        strerror(errno),__FILE__,__LINE__);
		exit(1);
	}

	/* Check if selected axis is available */
	if (!testBit(axis_code, abs_bits)) {
		fprintf(stderr,"ERROR: selected axis %s not available [%s:%d] (see available ones with fftest)\n",
		        axis_names[axis_index], __FILE__,__LINE__);
		exit(1);
	}

	/* get axis value range */
	if (ioctl(device_handle,EVIOCGABS(axis_code),&absinfo)<0) {
		fprintf(stderr,"ERROR: can not get axis value range (%s) [%s:%d]\n",
		        strerror(errno),__FILE__,__LINE__);
		exit(1);
	}

    //on récupère les valeurs minimales et maximales de rotation du volant à savoir 0x0000 et 0xFFFF
	axis_min=absinfo.minimum;
	axis_max=absinfo.maximum;
	if (axis_min>=axis_max) {
		fprintf(stderr,"ERROR: bad axis value range (%d,%d) [%s:%d]\n",
		        axis_min,axis_max,__FILE__,__LINE__);
		exit(1);
	}

	/* force feedback supported? */
	if (!testBit(FF_CONSTANT,ff_bits)) {
		fprintf(stderr,"ERROR: device (or driver) has no constant force feedback support [%s:%d]\n",
		        __FILE__,__LINE__);
		exit(1);
	}

	/* Switch off auto centering */
	if (autocenter_off) {
		memset(&event,0,sizeof(event));
		event.type=EV_FF;
		event.code=FF_AUTOCENTER;
		event.value=0;
		if (write(device_handle,&event,sizeof(event))!=sizeof(event)) {
			fprintf(stderr,"ERROR: failed to disable auto centering (%s) [%s:%d]\n",
				strerror(errno),__FILE__,__LINE__);
			exit(1);
		}
	}

	/* Initialize constant force effect */
	memset(&effect,0,sizeof(effect));
	effect.type=FF_CONSTANT;
	effect.id=-1;
	effect.trigger.button=0;
	effect.trigger.interval=0;
	effect.replay.length=0xffff;
	effect.replay.delay=0;
	effect.u.constant.level=0;
	effect.direction=0xC000;
	effect.u.constant.envelope.attack_length=0;
	effect.u.constant.envelope.attack_level=0;
	effect.u.constant.envelope.fade_length=0;
	effect.u.constant.envelope.fade_level=0;

	/* Upload effect */
	if (ioctl(device_handle,EVIOCSFF,&effect)<0) {
		fprintf(stderr,"ERROR: uploading effect failed (%s) [%s:%d]\n",
		        strerror(errno),__FILE__,__LINE__);
		exit(1);
	}

	/* Start effect */
	memset(&event,0,sizeof(event));
	event.type=EV_FF;
	event.code=effect.id;
	event.value=1;
	if (write(device_handle,&event,sizeof(event))!=sizeof(event)) {
		fprintf(stderr,"ERROR: starting effect failed (%s) [%s:%d]\n",
		        strerror(errno),__FILE__,__LINE__);
		exit(1);
	}
}




/* main: perform the spring simulation */
int main()
{   

    //on initialise le can0
    int s, i; 
    int nbytes;
    struct sockaddr_can addr;
    struct ifreq ifr;
    struct can_frame frame;
    struct can_frame frame_light;
    if ((s = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
        perror("Socket");
        return 1;
    }

    strcpy(ifr.ifr_name, "can0" );
    ioctl(s, SIOCGIFINDEX, &ifr);

    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if ((s = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
        perror("Socket");
        return 1;
    }

    //on bind le can0 pour dire à l'ordinateur que c'est bien celui-ci que l'on doit utiliser.
    if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("Bind");
        return 1;
    }

    struct input_event event;


    /* Open event device with write permission */
    device_handle = open(device_name,O_RDWR|O_NONBLOCK);

    //création de la première frame 
    frame.can_id = 0x321;
    frame.data[0]=0x00;
    frame.data[1]=0x00;
    frame.data[2]=0x00;
    frame.can_dlc = 3;

    //envoi de la première frame
    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
        perror("Write");
    return 1;
    }

    //création de la deuxième frame 
    frame_light.can_id = 0x123;
    frame_light.data[0]=0x00;
    frame_light.data[1]=0x00;
    frame_light.data[2]=0x00;
    frame_light.can_dlc = 3;

    //envoi de la deuxième frame
    if (write(s, &frame_light, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
        perror("Write");
    return 1;
    }

    /*on initialise deux variables qui vont nous permettre de switcher directement entre les deux clignotants et 
    les deux phares*/
    int etat_cligno=0;
    int etat_feux=0;


    double old;
    int autonome = 1;//variable permettant d'alterner entre le mode pilotage automatique et le mode pilotage manuel
	double time,position,center,force,nombre_tours,consigne_direction; //initialisatiuon des valeurs qui serviront au calcul du retour de force
    
    //variables pour le timeout
    double timout = 0.2;
    struct pollfd p[1];
    int t;

	/* Initialize device, create constant force effect */
	init_device();


	/* For ever */
	while(1) {

        //cas pilotage automatique
        if (autonome == 1)
        {   
            /* on met en place le timeout afin que le programme ne reste pas bloqué dans le read du can et passe à la suite si il n'a rien lu depuis 0.2s*/
            if (timout>0){
                fcntl(s,F_SETFL,O_NONBLOCK);
                p[0].fd = s;
                p[0].events = POLLIN;
                t = poll(p,1,timout);
            }

            struct can_filter rfilter[1];

            /*condition de filtrage*/
            rfilter[0].can_id   = 0x321;
            rfilter[0].can_mask = 0xFFF; //on veut laisser passer uniquement les ID 0x321
                                         //on utilise donc le masque 0xFFF

            setsockopt(s, SOL_CAN_RAW, CAN_RAW_FILTER, &rfilter, sizeof(rfilter));

            //on commence la lecture
            nbytes = read(s, &frame, sizeof(struct can_frame));

       
            /* Calculate spring force */

            //la force que l'on applique dépend de center. C'est cette variable center qui va décider de la position où le volant est considéré comme centré
            force = 5*( center - position ) * spring_strength;
            if (force >  1.0) force =  1.0;
            if (force < -1.0) force = -1.0;

            /* Set force and ask for joystick position */
            struct input_event event;

            /* Delete effect */
            if (stop_and_play && effect.id!=-1) {
                if (ioctl(device_handle,EVIOCRMFF,effect.id)<0) {
                    fprintf(stderr,"ERROR: removing effect failed (%s) [%s:%d]\n",
                            strerror(errno),__FILE__,__LINE__);
                    exit(1);
                }
                effect.id=-1;
            }

            /* Set force */
            if (force>1.0) force=1.0;
            else if (force<-1.0) force=-1.0;
            effect.u.constant.level=(short)(force*31500.0);
            effect.direction=0xC000;
            effect.u.constant.envelope.attack_level=(short)(force*31500.0); /* this one counts! */
            effect.u.constant.envelope.fade_level=(short)(force*31500.0); /* only to be safe */

            /* Upload effect */
            if (ioctl(device_handle,EVIOCSFF,&effect)<0) {
                perror("upload effect");
                /* We do not exit here. Indeed, too frequent updates may be
                * refused, but that is not a fatal error */
            }

            /* Start effect */
            if (stop_and_play && effect.id!=-1) {
                memset(&event,0,sizeof(event));
                event.type=EV_FF;
                event.code=effect.id;
                event.value=1;
                if (write(device_handle,&event,sizeof(event))!=sizeof(event)) {
                    fprintf(stderr,"ERROR: re-starting effect failed (%s) [%s:%d]\n",
                            strerror(errno),__FILE__,__LINE__);
                    exit(1);
                }
            }

        
            //Si l'ID de la frame que l'on reçoit est 321 c'est à dire celle correspondante à la direction
            if (frame.can_id == (0x321))
            {
                //Si la valeur de la direction est comprise entre 0 et 100
                if (frame.data[2]<=0x64){

                    //on convertit la valeur de la direction en un nombre entre 0 et 32767 correspondant à la moitié du nombre d'incréments du volant
                    consigne_direction=0x7FFF-((float)frame.data[2]/100.0*0x7FFF);

                    //on convertit ce nombre d'incrément en un nombre entre -1 et 1 coorespondant au nombre du tours du volant
                    center = ((double)((consigne_direction)-axis_min))*2.0/(axis_max-axis_min)-1.0;
                    old = consigne_direction;
                    
                }

                //Si la valeur de la direction est comprise entre 156 et 255
                if (frame.data[2]>=0x9C){

                    //on convertit la valeur de la direction en un nombre entre 32767 et 65535 correspondant à l'autre moitié du nombre d'incréments du volant
                    consigne_direction=((float)(0xFF-frame.data[2])/100.0*0x7FFF)+0x7FFF;

                    //on convertit ce nombre d'incrément en un nombre entre -1 et 1 coorespondant au nombre du tours du volant
                    center = ((double)((consigne_direction)-axis_min))*2.0/(axis_max-axis_min)-1.0;
                    old = consigne_direction;                    
                }

                //Si la valeur de la direction n'est pas comprise entre 0 et 255, alors la variable consigne_direction garde la valeur qu'elle avait avant
                else{
                    consigne_direction = old;
                }
            }
            

            /* Get events */
            //Boucle où on lit les valeurs récupérer sur le port USB du volant/pédalier
            while (read(device_handle,&event,sizeof(event))==sizeof(event)) {
                if (event.type==EV_ABS && event.code==axis_code) {
                    //On affecte la variable position entre -1 et 1 afin de calculer la force à appliquer par le moteur du volant
                    position=((double)((event.value)-axis_min))*2.0/(axis_max-axis_min)-1.0;
                    if (position>1.0) position=1.0;
                    else if (position<-1.0) position=-1.0;

                }   

                /*event.code=288 correspond à la touche croix. On a decidé que cette touche permettrait d'alterner entre le pilotage manuel et automatique
                event.value=1 signifie que l'on a appuyé sur la touche. Ici on veut donc passer en mode manuel car on est déjà en mode automatique*/
                if (event.value == 1 && event.code == 288){

                    /*on envoi sur une frame d'ID 0x124 la valeur 0 afin que celle ci puisse être récupérée par 
                    la STM 32 et que elle aussi passe en mode manuel*/
                    frame_light.can_id= 0x124;
                    frame_light.can_dlc = 1;
                    frame_light.data[0]=0x00;
                    autonome = 0;//on remet la variable autonome à 0 afin que le programme puisse passer dans son mode "pilotage manuel"

                    //envoi de la frame
                    if (write(s, &frame_light, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }
            }
           
    
        }







        if (autonome==0)
        {
            
            center = 0;//On place le centre du retour de force à 0. Le volant aura pour consigne de toujours revenir au centre

            /* Calculate spring force */
            force = 3*( center - position ) * spring_strength;
            if (force >  1.0) force =  1.0;
            if (force < -1.0) force = -1.0;

            /* Set force and ask for joystick position */
            struct input_event event;

            /* Delete effect */
            if (stop_and_play && effect.id!=-1) {
                if (ioctl(device_handle,EVIOCRMFF,effect.id)<0) {
                    fprintf(stderr,"ERROR: removing effect failed (%s) [%s:%d]\n",
                            strerror(errno),__FILE__,__LINE__);
                    exit(1);
                }
                effect.id=-1;
            }

            /* Set force */
            if (force>1.0) force=1.0;
            else if (force<-1.0) force=-1.0;
            effect.u.constant.level=(short)(force*31500.0);
            effect.direction=0xC000;
            effect.u.constant.envelope.attack_level=(short)(force*31500.0); /* this one counts! */
            effect.u.constant.envelope.fade_level=(short)(force*31500.0); /* only to be safe */

            /* Upload effect */
            if (ioctl(device_handle,EVIOCSFF,&effect)<0) {
                perror("upload effect");
                /* We do not exit here. Indeed, too frequent updates may be
                * refused, but that is not a fatal error */
            }

            /* Start effect */
            if (stop_and_play && effect.id!=-1) {
                memset(&event,0,sizeof(event));
                event.type=EV_FF;
                event.code=effect.id;
                event.value=1;
                if (write(device_handle,&event,sizeof(event))!=sizeof(event)) {
                    fprintf(stderr,"ERROR: re-starting effect failed (%s) [%s:%d]\n",
                            strerror(errno),__FILE__,__LINE__);
                    exit(1);
                }
            }

            /* Get events */
            //Boucle où on lit les valeurs récupérer sur le port USB du volant/pédalier
            while (read(device_handle,&event,sizeof(event))==sizeof(event)) {
                if (event.type==EV_ABS && event.code==axis_code) {

                    //On affecte la variable position entre -1 et 1 afin de calculer la force à appliquer par le moteur du volant
                    position=((double)((event.value)-axis_min))*2.0/(axis_max-axis_min)-1.0;
                    if (position>1.0) position=1.0;
                    else if (position<-1.0) position=-1.0;
                }

                //Cas où l'on "regarde" le volant
                if (event.type==EV_ABS && event.code==0){
                    frame.can_id = 0x321;//définition de l'Id de la frame qui va être envoyé
                    frame.can_dlc = 3;          

                    //Si le volant dépasse la moitié des valeurs possibles c'est à dire s'il est à droite     
                    if (event.value>0x7FFF){

                        /*on code la valeur récupérée entre 0xFF(un incrément à droite) et 0x9C(tout à droite) pour que cela
                        corresponde aux valeurs possibbles qui sont prises par le programme avsim 2D*/
                        float coef=(((float)(event.value-0x7FFF))/((float)0x7FFF));
                        signed char verif = (- coef*100);
                        if (verif<-100){
                            verif=-100;
                        }
                        frame.data[2]=(unsigned char)verif;
                        
                    }

                    //Si le volant est inférieur à la moitié des valeurs possibles c'est à dire s'il est à gauche     
                    else if (event.value<0x7FFF){

                        /*on code la valeur récupérée entre 0x00(un incrément à gauche) et 0x64(tout à gauche) pour que cela
                        corresponde aux valeurs possibbles qui sont prises par le programme avsim 2D*/
                        float coef = 1-(((float)event.value)/((float)0x7FFF));
                        frame.data[2]=coef*100;
                        if (frame.data[2]>100){
                            frame.data[2]=100;
                        }
                    }

                    //envoi de la frame sur le can0
                    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }
                


                //event.code=2 correspond à la pédale d'accélérateur
                if (event.type=EV_ABS) {
                    if (event.code==2){
                        frame.can_id = 0x321 ;
                        frame.can_dlc = 3;

                        //On convertit la valeur lue entre 0 et 100
                        float acc=(((float)event.value)/255)*100;

                        frame.data[0]=100-(int)(acc); /*On soustrait la valeur calculée à 100 pour envoyer la frame car 
                        le calibrage est telle que lorsque l'on appuie pas sur la pédale,la valeur renvoyée par celle ci est 255*/

                        //envoi de la frame
                        if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                            perror("Write");
                        return 1;
                        }
                    
                    }
                

                    //event.code = 5 correspond à la pédale de frein
                    if (event.code==5){  
                        frame.can_id = 0x321 ;
                        frame.can_dlc = 3;  

                        //On convertit la valeur lue entre 0 et 100
                        float frein=(((float)event.value)/255)*100;               

                        frame.data[1]=100-(int)(frein);/*On soustrait la valeur calculée à 100 pour envoyer la frame car 
                        le calibrage est telle que lorsque l'on appuie pas sur la pédale,la valeur renvoyée par celle ci est 255*/
                    
                        //envoi de la frame
                        if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                            perror("Write");
                        return 1;
                        }
                    }
                }

                /*event.code=288 correspond à la touche croix. On a decidé que cette touche permettrait d'alterner entre le pilotage manuel et automatique
                event.value=1 signifie que l'on a appuyé sur la touche. Ici on veut donc passer en mode automatique car on est déjà en mode manuel*/
                if (event.value == 1 && event.code == 288){

                    /*on envoi sur une frame d'ID 0x124 la valeur 1 afin que celle ci puisse être récupérée par 
                    la STM 32 et que elle aussi passe en mode automatique*/
                    frame_light.can_id= 0x124;
                    frame_light.can_dlc = 1;
                    frame_light.data[0]=0x01;
                    autonome = 1;//on remet la variable autonome à 1 afin que le programme puisse passer dans son mode "pilotage automatique"

                    //envoi de la frame
                    if (write(s, &frame_light, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }

                /*event.code=290 correspond à la touche rond. On a decidé que cette touche allumerait le clignotant droit
                event.value=1 signifie que l'on a appuyé sur la touche*/
                if (event.code==290 && event.value ==1){


                    frame_light.can_id = 0x123;//Id de la frame sur laquelle il y a la valeur des clignotants
                    frame_light.can_dlc = 2;  

                    //Si etat_cligno est différent de 1 c'est à dire si le clignotant droit n'est pas allumé
                    if (etat_cligno!=1){
                        frame_light.data[1]=0x01;//on allume le clignotant droit
                        etat_cligno=1;//on met etat_cligno à 1
                    }

                    /*Si etat cligno égal à 1, alors cela signifie que le clignotant droit est allumée et que l'on veut 
                    cette fois-ci l'éteindre*/
                    else{
                        frame_light.data[1]=0x00;//on éteint le clignotant droit.
                        etat_cligno=0;//on remet etat_cligno à 0
                    }


                    //envoi de la frame
                    if (write(s, &frame_light, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                    
                }
                    
                    

                //event.code=289 correspond à la touche carrée. On a decidé que cette touche allumerait le clignotant gauche
                if (event.value==1 && event.code==289){ 
                    frame_light.can_id = 0x123;
                    frame_light.can_dlc = 2;  

                    //Si etat_cligno est différent de 2 c'est à dire si le clignotant gauche n'est pas allumé
                    if (etat_cligno!=2){
                        frame_light.data[1]=0x02;//on allume le clignotant gauche en remettant aussi le clignotant droit à 0.
                        etat_cligno=2;
                    }
                    
                    /*Si etat cligno égal à 2, alors cela signifie que le clignotant gauche est allumée et que l'on veut 
                    cette fois-ci l'éteindre*/
                    else{
                        frame_light.data[1]=0x00;
                        etat_cligno=0;
                    }

                    //envoi de la frame
                    if (write(s, &frame_light, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }


                //event.code=291 correspond à la touche triangle. On a decidé que cette touche allumerait les warnings
                if (event.value==1 && event.code==291){ 
                    frame_light.can_id = 0x123;
                    frame_light.can_dlc = 2;  
                    
                    //Si etat_cligno est différent de 3 c'est à dire si les warnings ne sont pas allumés
                    if (etat_cligno!=3){
                        frame_light.data[1]=0x03;//on allume le clignotant gauche et le clignotant droit
                        etat_cligno=3;
                    }

                    /*Si etat cligno égal à 3, alors cela signifie que les warnings sont allumés et que l'on veut 
                    cette fois-ci les éteindre*/
                    else{
                        frame_light.data[1]=0x00;
                        etat_cligno=0;
                    }

                    //envoi de la frame
                    if (write(s, &frame_light, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }


                //event.code=708 correspond à la touche "-". On a decidé que cette touche allumerait les feux de croisement
                if (event.value==1 && event.code==708){ 
                    frame_light.can_id = 0x123;//Id de la frame sur laquelle il y a la valeur des phares
                    frame_light.can_dlc = 2;  

                    //Si etat_feux est différent de 1 c'est à dire si les feux de croisement ne sont pas allumés
                    if (etat_feux!=1){
                        frame_light.data[0]=0x01;//on allume les feux de croisement
                        etat_feux=1;//on affecte etat_feux à 1
                    }


                    /*Si etat_feux égal à 1, alors cela signifie que les feux de croisement sont allumés et que l'on veut 
                    cette fois-ci les éteindre*/
                    else{
                        frame_light.data[0]=0x00;
                        etat_feux=0;
                    }

                    //envoi de la frame
                    if (write(s, &frame_light, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }


                //event.code=707 correspond à la touche "+". On a decidé que cette touche allumerait les feux de route
                if (event.value==1 && event.code==707){ 
                    frame_light.can_id = 0x123;
                    frame_light.can_dlc = 2; 

                    //Si etat_feux est différent de 2 c'est à dire si les feux de route ne sont pas allumés 
                    if (etat_feux!=2){
                        frame_light.data[0]=0x02;//on allume les feux de route
                        etat_feux=2;
                    }

                    /*Si etat_feux égal à 2, alors cela signifie que les feux de route sont allumés et que l'on veut 
                    cette fois-ci les éteindre*/
                    else{
                        frame_light.data[0]=0x00;
                        etat_feux=0;
                    }

                    //envoi de la frame
                    if (write(s, &frame_light, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }
            }

		  
        }

		/* Next time... */
		usleep((unsigned long)(1000000.0/update_rate));

	}
}
