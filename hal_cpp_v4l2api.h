#ifndef HAL_CPP_V4L2API_H
#define HAL_CPP_V4L2API_H
#include <QThread>
#include <QImage>
#include <QObject>
// NOT PLAT_S5P6818
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <iostream>
#include <vector>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <include/videodev2.h>
#include <exception>

#include <linux/media.h>
#include <include/v4l2-subdev.h>
#include <include/v4l2-mediabus.h>
#include <include/videodev2.h>
#include "include/videodev2_nxp_media.h"
// PLAT_S5P6818
#include "libion/include/ion/ion.h"
#include "include/nxp-v4l2.h"
#include "nxp-v4l2-dev.h"
#define DEFAULT_WIDTH  800
#define DEFAULT_HEIGHT 600

#define MAX_BUFFER_COUNT 6

#define CHECK_COMMAND(command) do { \
        int ret = command; \
        if (ret < 0) { \
            fprintf(stderr, "line %d error!!!\n", __LINE__); \
            return ret; \
        } \
    } while (0)
#define V4L2_CID_CAMERA_MODE_CHANGE     (V4L2_CTRL_CLASS_CAMERA | 0x1003)


using namespace std;



//异常类
class VideoException : public exception
{
public:
    VideoException(string err):errStr(err) {}
    ~VideoException(){};
    const char* what()const  noexcept
    {
        return errStr.c_str();
    }
private:
    string errStr;
};

struct VideoFrame
{
    char *start; //保存内核空间映射到用户空间的空间首地址
    int length;//空间长度
};


class V4l2Api :public QThread
{
    Q_OBJECT
    friend class V4l2Api6818;
    friend class V4l2ApiMP1;
public:
    V4l2Api(const char *dname="/dev/video0", int count=4);
    ~V4l2Api();
    virtual int openVideo(int w, int h) = 0;
    virtual int closeVideo() = 0;
    virtual void grapImageVideo(char *imageBuffer, int *length) = 0;
    virtual bool yuyv_to_rgb888(unsigned char *yuyvdata, unsigned char *rgbdata, int picw, int pich) = 0;
    virtual int myrun() = 0;
private:
    virtual void video_init();
    virtual int video_mmap();
private:
    string deviceName;
    int vfd;//保存文件描述符
    int count;//缓冲区个数
    int WIDTH;
    int HEIGHT;
    vector<struct VideoFrame> framebuffers;

signals:
    void sendImage(QImage);
};

class V4l2Api6818 :public V4l2Api
{
    Q_OBJECT
public:
    V4l2Api6818(const char *dname="/dev/video0", int count=4);
    ~V4l2Api6818();
     int alloc_buffers(int ion_fd, int count, struct nxp_vid_buffer *bufs, int width, int height, int format);
     unsigned int get_size(int format, int num, int width, int height);
     int myrun() override;
     int openVideo(int w, int h) override;
     int closeVideo() override;
     void video_init() override;
     int video_mmap() override;
     void grapImageVideo(char *imageBuffer, int *length) override;
     bool yuyv_to_rgb888(unsigned char *yuyvdata, unsigned char *rgbdata, int picw , int pich ) override;
     void YUV422_to_RGB888(int width, int height, unsigned char* Y, unsigned char* U, unsigned char* V, unsigned char* RGB);
private:
     int ion_fd = -1;
     int width;
     int height;
     int clipper_id;
     int sensor_id;
     int video_id;
     int format;
     struct nxp_vid_buffer bufs[MAX_BUFFER_COUNT];
};

class V4l2ApiMP1 :public V4l2Api
{
    Q_OBJECT
public:
    V4l2ApiMP1(const char *dname="/dev/video0", int count=4);
    ~V4l2ApiMP1();
     int myrun() override;
     int openVideo(int w, int h) override;
     int closeVideo() override;
     void video_init() override;
     int video_mmap() override;
     void grapImageVideo(char *imageBuffer, int *length) override;
     bool yuyv_to_rgb888(unsigned char *yuyvdata, unsigned char *rgbdata, int picw, int pich) override;
private:
     int WIDTH;
     int HEIGHT;
};

class VideoApiFactory{
public:
    static V4l2Api *createVideoApi(){
#ifdef PLAT_S5P6818
        return new V4l2Api6818();
#elif PLAT_MP1C
        return new V4l2ApiMP1();
#elif PLAT_MP1A
        return new V4l2ApiMP1();
#endif
    }
};

#endif // V4L2API_H
