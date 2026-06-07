#include "lis3dh.h"
int fd3dh = 0;
struct input_event sendlis3dh()
{
    int err;
    struct input_event ev;

    err = read(fd3dh, &ev, sizeof(ev));
    if(err < 0){
        perror("read err");
    }

    switch(ev.type)
    {
    case EV_MSC:
        switch(ev.code)
        {
        case ABS_Z:
            return ev;
            break;
        case ABS_Y:
            return ev;
            break;
        }
    default:
        break;
    }
    usleep(100000);
    return ev;
}

void open_lis3dh()
{
    char buf[16];
    int ret_reaadlink;
    memset(buf,0,sizeof (buf));
    ret_reaadlink = readlink("/dev/input/by-path/platform-i2c-gpio.2-event",buf,sizeof (buf));
    if(ret_reaadlink < 0){
        perror("readlink error");
    }
    char event[16];
    strcpy(event,buf+3);
    char eventfile[32];
    sprintf(eventfile,"/dev/input/%s",event);
    fd3dh = open(eventfile, O_RDWR);
    if (fd3dh < 0) {
      perror("open event1 failed");
    }
    char sysbuf[MAX] = {0};

    snprintf(sysbuf, MAX, "echo 1 > /sys/class/input%s/device/device/enable_device",event);
    system(sysbuf);
}

void close_lis3dh()
{
    close(fd3dh);
}
