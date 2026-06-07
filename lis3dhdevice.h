#ifndef LIS3DHDEVICE_H
#define LIS3DHDEVICE_H

#include <QObject>
#include <cmath>
extern "C"{
#include "lis3dh.h"
}
class Lis3dhDevice : public QObject
{
    Q_OBJECT
public:
    Lis3dhDevice();
    ~Lis3dhDevice();
    void run();
signals:
    void change180();
    void change0();
};

#endif // LIS3DHDEVICE_H
