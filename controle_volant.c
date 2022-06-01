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

char direction;
int main()
{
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
    while(1){

        if (device_handle<0) {
            fprintf(stderr,"ERROR: can not open %s (%s) [%s:%d]\n",
                    device_name,strerror(errno),__FILE__,__LINE__);
            exit(1);
        }

        /* Which buttons has the device? */
        

        /* Get events */
        while (read(device_handle,&event,sizeof(event))==sizeof(event)) {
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

    }

    return 0;
}