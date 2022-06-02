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

#define DEFAULT_DEVICE_NAME "/dev/input/event6"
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
	axis_min=absinfo.minimum;
	axis_max=absinfo.maximum;
	printf("%d\r\n",axis_min);
	printf("%d\r\n",axis_max);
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
        printf("%d\r\n",device_handle);
        printf("%d\r\n",EVIOCSFF);
        printf("%d\r\n\n",&effect);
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





int main()
{
    double position,center,force;
    /* Initialize device, create constant force effect */
    init_device();
    /* For ever */

    /* Spring center oscillates */
    center = 0;
	
    int s, i; 
    int nbytes;
    struct sockaddr_can addr;
    struct ifreq ifr;
    struct can_frame frame;
    if ((s = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
        perror("Socket");
        return 1;
    }

    strcpy(ifr.ifr_name, "vcan0" );
    ioctl(s, SIOCGIFINDEX, &ifr);

    memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if ((s = socket(PF_CAN, SOCK_RAW, CAN_RAW)) < 0) {
        perror("Socket");
        return 1;
    }

    if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("Bind");
        return 1;
    }

    struct input_event event;


    /* Open event device with write permission */
    device_handle = open(device_name,O_RDWR|O_NONBLOCK);
    frame.can_id = 0x321;
    frame.data[0]=0x00;
    frame.data[1]=0x00;
    frame.data[2]=0x00;
    frame.can_dlc = 3;

    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
        perror("Write");
    return 1;
    }

    int etat_cligno=0;
    int etat_feux=0;
    position = 0;
 
    
    while(1){
        
        center =0;
        /* Calculate spring force */
		force = 2.2*( center - position ) * spring_strength;
		if (force >  1.0) force =  1.0;
		if (force < -1.0) force = -1.0;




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
        effect.u.constant.level=(short)(force*32767.0);
        effect.direction=0xC000;
        effect.u.constant.envelope.attack_level=(short)(force*32767.0); /* this one counts! */
        effect.u.constant.envelope.fade_level=(short)(force*32767.0); /* only to be safe */
        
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

		/* Next time... */
		usleep((unsigned long)(1000000.0/update_rate));

	

        if (device_handle<0) {
            fprintf(stderr,"ERROR: can not open %s (%s) [%s:%d]\n",
                    device_name,strerror(errno),__FILE__,__LINE__);
            exit(1);
        }

        /* Which buttons has the device? */
        

        /* Get events */
        while (read(device_handle,&event,sizeof(event))==sizeof(event)) {
            if (event.type==EV_ABS && event.code==axis_code) {
			position=((double)((event.value)-axis_min))*2.0/(axis_max-axis_min)-1.0;
			printf("position:%f\r\n",position);
			printf("value:%d\r\n",event.value);
			printf("min:%d\r\n",axis_min);
			printf("max:%d\r\n\n",axis_max);
			if (position>1.0) position=1.0;
			else if (position<-1.0) position=-1.0;
		}
            
            printf("type:%d\r\n",event.type);
            printf("code:%d\r\n\n",event.code);

            
                if (event.type==EV_ABS && event.code==0){
                    frame.can_id = 0x321;
                    frame.can_dlc = 3;
                    printf("volant\r\n");
                    printf("value:%d\r\n",event.value);                    
                    if (event.value>0x7FFF){
                        float coef=(((float)(event.value-0x7FFF))/((float)0x7FFF));
                        signed char verif = (- coef*100);
                        if (verif<-100){
                            verif=-100;
                        }
                        frame.data[2]=(unsigned char)verif;
                    }

                    else if (event.value<0x7FFF){
                        float coef = 1-(((float)event.value)/((float)0x7FFF));
                        frame.data[2]=coef*100;
                        if (frame.data[2]>100){
                            frame.data[2]=100;
                        }
                    }
                    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                    printf("value:%d\r\n\n",event.value);     
                }
                
                if (event.code==2){
                    frame.can_id = 0x321 ;
                    frame.can_dlc = 3;
                    printf("Accélération\r\n");
                    float acc=(((float)event.value)/255)*100;
                    frame.data[0]=100-(int)(acc);
                    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }

                if (event.code==5){  
                    frame.can_id = 0x321 ;
                    frame.can_dlc = 3;  
                    printf("Freins\r\n");
                    float frein=(((float)event.value)/255)*100;                
                    frame.data[1]=100-(int)(frein);
                    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }

                if (event.value==1 && event.code==290){ 
                    frame.can_id = 0x123;
                    frame.can_dlc = 2;  
                    printf("Cligno gauche\r\n");
                    if (etat_cligno!=1){
                        frame.data[1]=0x01;
                        etat_cligno=1;
                    }

                    else{
                        frame.data[1]=0x00;
                        etat_cligno=0;
                    }

                    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }

                if (event.value==1 && event.code==289){ 
                    frame.can_id = 0x123;
                    frame.can_dlc = 2;  
                    printf("Cligno droit\r\n");
                    if (etat_cligno!=2){
                        frame.data[1]=0x02;
                        etat_cligno=2;
                    }

                    else{
                        frame.data[1]=0x00;
                        etat_cligno=0;
                    }
                    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }

                if (event.value==1 && event.code==291){ 
                    frame.can_id = 0x123;
                    frame.can_dlc = 2;  
                    if (etat_cligno!=3){
                        frame.data[1]=0x03;
                        etat_cligno=3;
                    }

                    else{
                        frame.data[1]=0x00;
                        etat_cligno=0;
                    }
                    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }

                if (event.value==1 && event.code==708){ 
                    frame.can_id = 0x123;
                    frame.can_dlc = 2;  
                    if (etat_feux!=1){
                        frame.data[0]=0x01;
                        etat_feux=1;
                    }

                    else{
                        frame.data[0]=0x00;
                        etat_feux=0;
                    }
                    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }

                if (event.value==1 && event.code==707){ 
                    frame.can_id = 0x123;
                    frame.can_dlc = 2;  
                    if (etat_feux!=2){
                        frame.data[0]=0x02;
                        etat_cligno=2;
                    }

                    else{
                        frame.data[0]=0x00;
                        etat_cligno=0;
                    }
                    if (write(s, &frame, sizeof(struct can_frame)) != sizeof(struct can_frame)) {
                        perror("Write");
                    return 1;
                    }
                }

                
            
        }
        usleep((unsigned long)(1000000.0/update_rate));

    }

    return 0;
}