#include "lis3dhdevice.h"

Lis3dhDevice::Lis3dhDevice()
{
    open_lis3dh();
}

Lis3dhDevice::~Lis3dhDevice()
{
    close_lis3dh();
}

void Lis3dhDevice::run()
{
    double lis3dhx = 0;
    double lis3dhy = 0;
    double lis3dhz = 0;
    while(1){
    struct input_event ev = sendlis3dh();
    printf("while\n");
    switch(ev.type)
    {
    printf("run\n");
    case EV_MSC:
        switch(ev.code)
        {
        case ABS_Z:
            lis3dhz = ev.value;
            break;
        case ABS_Y:
            lis3dhy = ev.value;
            break;
        }
    default:
        break;
    }

    if(lis3dhy < -600){
        emit change180();
    }else{
        emit change0();
    }
    }
}
