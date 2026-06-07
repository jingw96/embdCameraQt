#include "hal_cpp_v4l2api.h"
#include <QDebug>
#include <QImage>
//#include <jpeglib.h>
V4l2Api::V4l2Api(const char *dname, int count):deviceName(dname),count(count)
{

}

V4l2Api::~V4l2Api()
{

}

int V4l2Api::openVideo(int w, int h)
{

}

int V4l2Api::closeVideo()
{

}

void V4l2Api::grapImageVideo(char *imageBuffer, int *length)
{

}

void V4l2Api::video_init()
{

}

int V4l2Api::video_mmap()
{

}

bool V4l2Api::yuyv_to_rgb888(unsigned char *yuyvdata, unsigned char *rgbdata, int picw, int pich)
{

}

int V4l2Api::myrun()
{

}

V4l2ApiMP1::V4l2ApiMP1(const char *dname, int count)
{
    V4l2ApiMP1::video_init();
}

V4l2ApiMP1::~V4l2ApiMP1()
{

}

int V4l2ApiMP1::myrun()
{
    qDebug() << "V4l2ApiMP1::myrun() called";
    char buffer[WIDTH*HEIGHT*4];
    char rgbbuffer[WIDTH*HEIGHT*4];
    int len;
    while(1)
    {
        grapImageVideo(buffer, &len);
        yuyv_to_rgb888((unsigned char *)buffer, (unsigned char *)rgbbuffer,WIDTH,HEIGHT);

        qDebug() << "RGB to QImage" ;
        //把RGB数据转为QImage
        QImage image((uchar*)rgbbuffer, WIDTH, HEIGHT, QImage::Format_RGB888);

      //  emit sendImage(image);
        usleep(10);
        qDebug() << "emit" ;
    }
}

int V4l2ApiMP1::openVideo(int w, int h)
{
    WIDTH = w;
    HEIGHT = h;
    video_mmap();
#if 1
    //开始采集
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    int ret  =  ioctl(this->vfd, VIDIOC_STREAMON, &type);
    if(ret < 0)
    {
        perror("start fail");
    }
#endif
}

int V4l2ApiMP1::closeVideo()
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    int ret  =  ioctl(this->vfd, VIDIOC_STREAMOFF, &type);
    if(ret < 0)
    {
        perror("stop fail");
    }
    //释放映射
    for(int i=0; i<this->framebuffers.size(); i++)
    {
        munmap(framebuffers.at(i).start, framebuffers.at(i).length);
    }
}

void V4l2ApiMP1::video_init()
{
    //1.打开设备
    this->vfd = ::open("/dev/v4l-subdev0", O_RDWR);
    if(this->vfd < 0)
    {
        qDebug("open fail");

    }
    //2.配置采集属性
    struct v4l2_format vfmt;
    vfmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; //
    vfmt.fmt.pix.width = WIDTH;
    vfmt.fmt.pix.height = HEIGHT;
    vfmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;//（设置视频输出格式，但是要摄像头支持4:2:2）
    //通过ioctl把属性写入设备
    int ret  = ioctl(this->vfd, VIDIOC_S_FMT, &vfmt);
    if(ret < 0)
    {
        return;
    }
    //通过ioctl从设备获取属性
    memset(&vfmt, 0, sizeof(vfmt));
    vfmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ret = ioctl(this->vfd, VIDIOC_G_FMT, &vfmt);
    if(ret < 0)
    {
        return;
    }

    if(vfmt.fmt.pix.width == WIDTH && vfmt.fmt.pix.height==HEIGHT
            && vfmt.fmt.pix.pixelformat == V4L2_PIX_FMT_YUYV)
    {

    }
    else
    {
        return;
    }
}

int V4l2ApiMP1::video_mmap()
{
    //1申请缓冲区队列
    struct v4l2_requestbuffers reqbuffer;
    reqbuffer.count = this->count;//申请缓冲区队列长度
    reqbuffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    reqbuffer.memory = V4L2_MEMORY_MMAP;
    int ret = ioctl(this->vfd, VIDIOC_REQBUFS, &reqbuffer);
    if(ret < 0)
    {
        return -1;
    }

    //2.映射
    for(int i=0; i<this->count; i++)
    {
        struct VideoFrame frame;

        struct v4l2_buffer mapbuffer;
        mapbuffer.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        mapbuffer.index = i;
        mapbuffer.memory = V4L2_MEMORY_MMAP;
        //从队列中拿到内核空间
        ret  = ioctl(this->vfd, VIDIOC_QUERYBUF, &mapbuffer);
        if(ret < 0)
        {
            return -1;
    //        VideoException vexp("get fail");//创建异常对象
    //        throw vexp;
        }
        //映射
        frame.length = mapbuffer.length;
        frame.start = (char *)mmap(NULL, mapbuffer.length, PROT_READ|PROT_WRITE, MAP_SHARED, this->vfd, mapbuffer.m.offset);

        //空间放回队列中（内核空间）
        ret = ioctl(this->vfd, VIDIOC_QBUF, &mapbuffer);

        //把frame添加到容器framebuffers
        framebuffers.push_back(frame);
    }
}

void V4l2ApiMP1::grapImageVideo(char *imageBuffer, int *length)
{
    qDebug() << "grapImage" ;

    //select (rfds, wfds, efds, time)

    struct v4l2_buffer readbuf;
    readbuf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    readbuf.memory = V4L2_MEMORY_MMAP;
    //perror("read");
    if(ioctl(this->vfd, VIDIOC_DQBUF, &readbuf)<0)//取一针数据
    {
        perror("read image fail");
    }
    //printf("%ld\n", readbuf.length);
    *length = readbuf.length;
    memcpy(imageBuffer,framebuffers[readbuf.index].start, framebuffers[readbuf.index].length);

    //把用完的队列空间放回队列中重复使用
    if(ioctl(vfd, VIDIOC_QBUF, &readbuf)<0)
    {
        perror("destroy fail");
        exit(1);
    }
    qDebug() << "grapImage end" ;
}
bool V4l2ApiMP1::yuyv_to_rgb888(unsigned char *yuyvdata, unsigned char *rgbdata, int picw, int pich)
{
    qDebug() << "yuyv_to_rgb888" ;
    int i, j;
    unsigned char y1,y2,u,v;
    int r1,g1,b1,r2,g2,b2;

    //确保所转的数据或要保存的地址有效
    if(yuyvdata == NULL || rgbdata == NULL)
    {
        return false;
    }

    int tmpw = picw/2;
    for(i=0; i<pich; i++)
    {
        for(j=0; j<tmpw; j++)// 640/2  == 320
        {
            //yuv422
            //R = 1.164*(Y-16) + 1.159*(V-128);
            //G = 1.164*(Y-16) - 0.380*(U-128)+ 0.813*(V-128);
            //B = 1.164*(Y-16) + 2.018*(U-128));

            //下面的四个像素为：[Y0 U0 V0] [Y1 U1 V1] -------------[Y2 U2 V2] [Y3 U3 V3]
            //存放的码流为：    Y0 U0 Y1 V1------------------------Y2 U2 Y3 V3
            //映射出像素点为：  [Y0 U0 V1] [Y1 U0 V1]--------------[Y2 U2 V3] [Y3 U2 V3]

            //获取每个像素yuyv数据   YuYv
            y1 = *(yuyvdata + (i*tmpw+j)*4);                //yuv像素的Y
            u  = *(yuyvdata + (i*tmpw+j)*4+1);              //yuv像素的U
            y2 = *(yuyvdata + (i*tmpw+j)*4+2);
            v  = *(yuyvdata + (i*tmpw+j)*4+3);

            //把yuyv数据转换为rgb数据
            r1 = 1.164*(y1-16) + 2.018*(u-128);
            g1= 1.164*(y1-16) - 0.380*(v-128)- 0.394*(v-128);
            b1 = 1.164*(y1-16) + 1.159*(v-128);
            r2 = 1.164*(y2-16) + 2.018*(u-128);
            g2= 1.164*(y2-16) - 0.380*(v-128)- 0.394*(v-128);
            b2 = 1.164*(y2-16) + 1.159*(v-128);

            if(r1 > 255) r1=255;
            else if(r1 < 0) r1 = 0;

            if(g1 > 255) g1=255;
            else if(g1 < 0) g1 = 0;

            if(b1 > 255) b1=255;
            else if(b1 < 0) b1 = 0;

            if(r2 > 255) r2=255;
            else if(r2 < 0) r2 = 0;

            if(g2 > 255) g2=255;
            else if(g2 < 0) g2 = 0;

            if(b2 > 255) b2=255;
            else if(b2 < 0) b2 = 0;

            //把rgb值保存于rgb空间 数据为反向
//            rgbdata[((pich-1-i)*tmpw+j)*6]     = (unsigned char)b1;
//            rgbdata[((pich-1-i)*tmpw+j)*6 + 1] = (unsigned char)g1;
//            rgbdata[((pich-1-i)*tmpw+j)*6 + 2] = (unsigned char)r1;
//            rgbdata[((pich-1-i)*tmpw+j)*6 + 3] = (unsigned char)b2;
//            rgbdata[((pich-1-i)*tmpw+j)*6 + 4] = (unsigned char)g2;
//            rgbdata[((pich-1-i)*tmpw+j)*6 + 5] = (unsigned char)r2;

            rgbdata[((i+1)*tmpw+j)*6]     = (unsigned char)b1;
            rgbdata[((i+1)*tmpw+j)*6 + 1] = (unsigned char)g1;
            rgbdata[((i+1)*tmpw+j)*6 + 2] = (unsigned char)r1;
            rgbdata[((i+1)*tmpw+j)*6 + 3] = (unsigned char)b2;
            rgbdata[((i+1)*tmpw+j)*6 + 4] = (unsigned char)g2;
            rgbdata[((i+1)*tmpw+j)*6 + 5] = (unsigned char)r2;
        }
    }
    memcpy(yuyvdata,rgbdata,HEIGHT*WIDTH*3);
    qDebug() << "yuyv_to_rgb888 end" <<yuyvdata <<rgbdata;
    return true;
}

V4l2Api6818::V4l2Api6818(const char *dname, int count)
{
    V4l2Api6818::video_init();
}

V4l2Api6818::~V4l2Api6818()
{
    this->closeVideo();
}

int V4l2Api6818::myrun() {
    CHECK_COMMAND(v4l2_streamon(clipper_id));
    int capture_index = 0;
    int count = 10000;
    WIDTH = 1024;
    HEIGHT = 768;

    uchar *perframe = (unsigned char *)malloc(WIDTH * HEIGHT * 3);
    unsigned char *bufY = (unsigned char *)malloc(WIDTH * HEIGHT);
    unsigned char *bufU = (unsigned char *)malloc(WIDTH * HEIGHT / 2);
    unsigned char *bufV = (unsigned char *)malloc(WIDTH * HEIGHT / 2);

    while (count >= 0) {
      struct nxp_vid_buffer *buf = &bufs[capture_index];
      CHECK_COMMAND(v4l2_dqbuf(clipper_id, buf->plane_num, &capture_index, NULL));

      // 检查内存分配是否成功
    if (bufY == NULL || bufU == NULL || bufV == NULL || perframe == NULL) {
        qDebug() << "Memory allocation failed for buffer components";
        free(bufY);
        free(bufU);
        free(bufV);
        free(perframe);
        break;
      }

      memcpy(bufY, buf->virt[0], buf->sizes[0]);
      memcpy(bufU, buf->virt[1], buf->sizes[1]);
      memcpy(bufV, buf->virt[2], buf->sizes[2]);

      YUV422_to_RGB888(WIDTH, HEIGHT, bufY, bufU, bufV, perframe);

      QImage image(perframe, WIDTH, HEIGHT, QImage::Format_RGB888);
      emit sendImage(image);

      // 将处理后的缓冲区重新入队，准备下一次捕获
      CHECK_COMMAND(v4l2_qbuf(clipper_id, buf->plane_num, capture_index, buf, -1, NULL));
      count--;
    }

    // 释放循环外分配的内存
    free(bufY);
    free(bufU);
    free(bufV);
    free(perframe);
}

int V4l2Api6818::openVideo(int w,int h) {
    width = w;
    height = h;
    ion_fd = ion_open();
    if (ion_fd < 0) {
    fprintf(stderr, "can't open ion!!!\n");
      throw std::runtime_error("Failed to open ion");
    }
    struct V4l2UsageScheme s;
    memset(&s, 0, sizeof(s));
    s.useClipper0 = true;
    s.useDecimator0 = true;
    s.useMlc0Video = true;

    // 初始化 V4L2，配置视频捕获格式和裁剪
    CHECK_COMMAND(v4l2_init(&s));
    CHECK_COMMAND(v4l2_set_format(clipper_id, width, height, format));
    CHECK_COMMAND(v4l2_set_crop(clipper_id, 0, 0, width, height));
    CHECK_COMMAND(v4l2_set_format(sensor_id, width, height, V4L2_MBUS_FMT_YUYV8_2X8));

    V4l2Api6818::video_mmap();
    // 分配和初始化视频缓冲区
    CHECK_COMMAND(alloc_buffers(ion_fd, MAX_BUFFER_COUNT, bufs, width, height, format));
    printf("vid_buf: %p, %p, %p, %p\n", bufs[0].virt[0], bufs[1].virt[0], bufs[2].virt[0], bufs[3].virt[0]);

    for (int i = 0; i < MAX_BUFFER_COUNT; i++) {
    struct nxp_vid_buffer *buf = &bufs[i];
    printf("buf plane num: %d\n", buf->plane_num);
    CHECK_COMMAND(v4l2_qbuf(clipper_id, buf->plane_num, i, buf, -1, NULL));
  }
}

int V4l2Api6818::closeVideo() {
  if (ion_fd >= 0) {
    close(ion_fd);
    ion_fd = -1;
  }
//  v4l2_exit();
  // 停止视频流并退出
  CHECK_COMMAND(v4l2_streamoff(clipper_id));
  v4l2_exit();
  close(ion_fd);
}

void V4l2Api6818::video_init()
{
    clipper_id = nxp_v4l2_clipper0;
    sensor_id = nxp_v4l2_sensor0;
    format = V4L2_PIX_FMT_YUV422P;
}

int V4l2Api6818::video_mmap()
{
    // 请求视频设备的缓冲区
    CHECK_COMMAND(v4l2_reqbuf(clipper_id, MAX_BUFFER_COUNT));
}

void V4l2Api6818::grapImageVideo(char *imageBuffer, int *length)
{
}

bool V4l2Api6818::yuyv_to_rgb888(unsigned char *yuyvdata, unsigned char *rgbdata, int picw, int pich)
{
}

void V4l2Api6818::YUV422_to_RGB888(int width, int height, unsigned char *Y, unsigned char *U, unsigned char *V, unsigned char *RGB)
{
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
          int Y_index = y * width + x;
          int UV_index = (y * width / 2) + (x / 2);  // YUV422P的色度采样率为2:1

          unsigned char Y_val = Y[Y_index];
          unsigned char U_val = U[UV_index];
          unsigned char V_val = V[UV_index];

          // 使用BT.709色彩空间的转换公式
          int R = Y_val + 1.5748 * (V_val - 128);
          int G = Y_val - 0.187324 * (U_val - 128) - 0.468124 * (V_val - 128);
          int B = Y_val + 1.8556 * (U_val - 128);

          // 确保RGB值位于0到255之间
          R = R < 0 ? 0 : R > 255 ? 255 : R;
          G = G < 0 ? 0 : G > 255 ? 255 : G;
          B = B < 0 ? 0 : B > 255 ? 255 : B;

          int RGB_index = y * width * 3 + x * 3;
          RGB[RGB_index] = (unsigned char)R;
          RGB[RGB_index + 1] = (unsigned char)G;
          RGB[RGB_index + 2] = (unsigned char)B;
        }
      }
}

unsigned int V4l2Api6818::get_size(int format, int num, int width, int height)
{
    int size;

    switch (format) {
    case V4L2_PIX_FMT_YUYV:
        if (num > 0) return 0;
        size = (width * height) * 2;
        break;
    case V4L2_PIX_FMT_YUV420M:
        if (num == 0) {
            size = width * height;
        } else {
            size = (width * height) >> 2;
        }
        break;
    case V4L2_PIX_FMT_YUV422P:
        if (num == 0) {
            size = width * height;
        } else {
            size = (width * height) >> 1;
        }
        break;
    case V4L2_PIX_FMT_YUV444:
        size = width * height;
        break;
    default:
        size = width * height * 2;
        break;
    }

    return size;
}

int V4l2Api6818::alloc_buffers(int ion_fd, int count, struct nxp_vid_buffer *bufs, int width, int height, int format)
{
    int ret;
    int i, j;
    struct nxp_vid_buffer *buffer;
    int plane_num;

    // 确定平面数
    if (format == V4L2_PIX_FMT_YUYV || format == V4L2_PIX_FMT_RGB565) {
        plane_num = 1;
    } else {
        plane_num = 3;
    }

    // 循环分配缓冲区
    for (i = 0; i < count; i++) {
        buffer = &bufs[i];
        printf("[Buffer %d] --->\n", i);

        // 遍历每个平面
        for (j = 0; j < plane_num; j++) {

             // 获取缓冲区大小
            buffer->sizes[j] = get_size(format, j, width, height);

            // 使用ION进行内存分配
            ret = ion_alloc_fd(ion_fd, buffer->sizes[j], 0, ION_HEAP_NXP_CONTIG_MASK, 0, &buffer->fds[j]);
            if (ret < 0) {
                fprintf(stderr, "failed to ion_alloc_fd()\n");
                return ret;
            }

            // 使用mmap映射内存
            buffer->virt[j] = (char *)mmap(NULL, buffer->sizes[j], PROT_READ | PROT_WRITE, MAP_SHARED, buffer->fds[j], 0);
            if (!buffer->virt[j]) {
                fprintf(stderr, "failed to mmap\n");
                return ret;
            }

            // 获取物理地址
            ret = ion_get_phys(ion_fd, buffer->fds[j], &buffer->phys[j]);
            if (ret < 0) {
                fprintf(stderr, "failed to get phys\n");
                return ret;
            }

            // 输出缓冲区信息
            buffer->plane_num = plane_num;
            printf("\tplane %d: fd(%d), size(%d), phys(0x%x), virt(0x%x)\n",
                    j, buffer->fds[j], buffer->sizes[j], buffer->phys[j], buffer->virt[j]);
        }
    }

    return 0;
}


