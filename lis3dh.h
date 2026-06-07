#ifndef LIS3DH_H
#define LIS3DH_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <linux/input.h>

#define BRIEF_LINES 3
#define MAX 128
extern void open_lis3dh();
extern void close_lis3dh();
extern struct input_event sendlis3dh();

#endif // LIS3DH_H
