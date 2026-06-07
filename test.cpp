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

#include <linux/media.h>
#include <linux/v4l2-subdev.h>
#include <linux/v4l2-mediabus.h>
#include <linux/videodev2.h>
#include <linux/videodev2_nxp_media.h>

#include "libion/include/ion/ion.h"
#include "include/nxp-v4l2.h"

//#define DEFAULT_WIDTH  640
//#define DEFAULT_HEIGHT 480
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


// # ./test w h
int main(int argc, char *argv[])
{
//    int ion_fd = ion_open();
//    int width;
//    int height;
//    // int module = 0;
//    int clipper_id = nxp_v4l2_clipper0;
//    int sensor_id = nxp_v4l2_sensor0;
//    int video_id = nxp_v4l2_mlc0_video;
//    int format = V4L2_PIX_FMT_YUV420;
//    // int format = V4L2_PIX_FMT_YUV422P;
//    // int format = V4L2_PIX_FMT_YUV444;
//    // int format = V4L2_PIX_FMT_YUYV;
//    if (ion_fd < 0) {
//        fprintf(stderr, "can't open ion!!!\n");
//        return -EINVAL;
//    }

//    if (argc >= 3) {
//        width = atoi(argv[1]);
//        height = atoi(argv[2]);
//    } else {
//        printf("usage: ./test width height");
//        return 0;
//    }

//    struct V4l2UsageScheme s;
//    memset(&s, 0, sizeof(s));

//    s.useClipper0 = true;
//    s.useDecimator0 = true;
//    clipper_id = nxp_v4l2_clipper0;
//    sensor_id = nxp_v4l2_sensor0;
//    s.useMlc0Video = true;

//    printf("width %d, height %d\n", width, height);

//    CHECK_COMMAND(v4l2_init(&s));
//    CHECK_COMMAND(v4l2_set_format(clipper_id, width, height, format));
//    CHECK_COMMAND(v4l2_set_crop(clipper_id, 0, 0, width, height));

//    CHECK_COMMAND(v4l2_set_format(sensor_id, width, height, V4L2_MBUS_FMT_YUYV8_2X8));

//#if 1 /* liuzh test */
//    CHECK_COMMAND(v4l2_set_format(video_id, width, height, format));

//    if (width > 1280 || height > 800)
//        CHECK_COMMAND(v4l2_set_crop(video_id, 0, 0, 1280, 800));
//    else
//        CHECK_COMMAND(v4l2_set_crop(video_id, 0, 0, width, height));
//#endif
//#if 0
//    if (width > 1024 || height > 768) {
//        printf("set sensor mode to capture\n");
//        CHECK_COMMAND(v4l2_set_ctrl(sensor_id, V4L2_CID_CAMERA_MODE_CHANGE, 1));
//    } else {
//        printf("set sensor mode to preview\n");
//        CHECK_COMMAND(v4l2_set_ctrl(sensor_id, V4L2_CID_CAMERA_MODE_CHANGE, 0));
//    }
//#endif

//#if 1 /* liuzh mask */
//    CHECK_COMMAND(v4l2_set_ctrl(video_id, V4L2_CID_MLC_VID_PRIORITY, 0));
//    CHECK_COMMAND(v4l2_set_ctrl(video_id, V4L2_CID_MLC_VID_COLORKEY, 0x0));
//    CHECK_COMMAND(v4l2_reqbuf(clipper_id, MAX_BUFFER_COUNT));
//    CHECK_COMMAND(v4l2_reqbuf(video_id, MAX_BUFFER_COUNT));
//#else
//    CHECK_COMMAND(v4l2_reqbuf(clipper_id, MAX_BUFFER_COUNT));
//#endif

//    printf("alloc video\n");
//    struct nxp_vid_buffer bufs[MAX_BUFFER_COUNT];
//    CHECK_COMMAND(alloc_buffers(ion_fd, MAX_BUFFER_COUNT, bufs, width, height, format));
//    printf("vid_buf: %p, %p, %p, %p\n", bufs[0].virt[0], bufs[1].virt[0], bufs[2].virt[0], bufs[3].virt[0]);

//    int i;
//	int ret;
//    for (i = 0; i < MAX_BUFFER_COUNT; i++) {
//        struct nxp_vid_buffer *buf = &bufs[i];
//        printf("buf plane num: %d\n", buf->plane_num);
//        CHECK_COMMAND(v4l2_qbuf(clipper_id, buf->plane_num, i, buf, -1, NULL));
//    }

//    CHECK_COMMAND(v4l2_streamon(clipper_id));

//    int out_index = 0;
//    int out_dq_index = 0;
//    int out_q_count = 0;
//    bool started_out = false;
//    int j;
//    unsigned short *prgb_data;
//    struct nxp_vid_buffer *rgb_buf;
//    int capture_index = 0;
//    int count = 10000;
//    if (argc >= 5)
//        count = atoi(argv[3]);
//    while (count >= 0) {
//        struct nxp_vid_buffer *buf = &bufs[capture_index];
//        CHECK_COMMAND(v4l2_dqbuf(clipper_id, buf->plane_num, &capture_index, NULL));
//        // printf("====>capture_index: %d\n", capture_index);
//#if 1 /* liuzh test */
//        CHECK_COMMAND(v4l2_qbuf(video_id, buf->plane_num, out_index, buf, -1, NULL));
//#endif
//        out_q_count++;
//        out_index++;
//        out_index %= MAX_BUFFER_COUNT;

//        if (!started_out) {
//#if 1 /* liuzh test */
//            CHECK_COMMAND(v4l2_streamon(video_id));
//#endif
//			started_out = true;
//        }

//        if (out_q_count >= MAX_BUFFER_COUNT) {
//#if 1 /* liuzh test */
//            CHECK_COMMAND(v4l2_dqbuf(video_id, buf->plane_num, &out_dq_index, NULL));
//#endif
//			out_q_count--;
//        }

//        CHECK_COMMAND(v4l2_qbuf(clipper_id, buf->plane_num, capture_index, buf, -1, NULL));
//        count--;
//    }

//#if 1 /* liuzh test */
//    CHECK_COMMAND(v4l2_streamoff(video_id));
//#endif
//	CHECK_COMMAND(v4l2_streamoff(clipper_id));

//    v4l2_exit();
//    close(ion_fd);

    // 打开 ION 设备，用于分配内存。
    int ion_fd = ion_open();
    int width;
    int height;
    // 定义使用的视频设备ID和格式
    int clipper_id = nxp_v4l2_clipper0;
    int sensor_id = nxp_v4l2_sensor0;
    int video_id = nxp_v4l2_mlc0_video;
    int format = V4L2_PIX_FMT_YUV420; // 设置像素格式为YUV420

    // 错误检查，确保能够打开ION设备
    if (ion_fd < 0) {
      fprintf(stderr, "can't open ion!!!\n");
      return -EINVAL;
    }

    // 从命令行参数获取视频的宽度和高度
    if (argc >= 3) {
      width = atoi(argv[1]);
      height = atoi(argv[2]);
    } else {
      printf("usage: ./test width height");
      return 0;
    }

    // 初始化视频使用方案结构体，并设置相关设备使用标志
    struct V4l2UsageScheme s;
    memset(&s, 0, sizeof(s));
    s.useClipper0 = true;
    s.useDecimator0 = true;
    clipper_id = nxp_v4l2_clipper0;
    sensor_id = nxp_v4l2_sensor0;
    s.useMlc0Video = true;

    // 输出当前设置的宽度和高度
    printf("width %d, height %d\n", width, height);

    // 初始化 V4L2，配置视频捕获格式和裁剪
    CHECK_COMMAND(v4l2_init(&s));
    CHECK_COMMAND(v4l2_set_format(clipper_id, width, height, format));
    CHECK_COMMAND(v4l2_set_crop(clipper_id, 0, 0, width, height));
    CHECK_COMMAND(v4l2_set_format(sensor_id, width, height, V4L2_MBUS_FMT_YUYV8_2X8));

    // 针对不同的分辨率进行视频设备的配置，包括格式和裁剪设置
    CHECK_COMMAND(v4l2_set_format(video_id, width, height, format));
    if (width > 1280 || height > 800)
      CHECK_COMMAND(v4l2_set_crop(video_id, 0, 0, 1280, 800));
    else
      CHECK_COMMAND(v4l2_set_crop(video_id, 0, 0, width, height));

    // 设置视频设备的控制参数，如优先级和色键
    CHECK_COMMAND(v4l2_set_ctrl(video_id, V4L2_CID_MLC_VID_PRIORITY, 0));
    CHECK_COMMAND(v4l2_set_ctrl(video_id, V4L2_CID_MLC_VID_COLORKEY, 0x0));

    // 请求视频设备的缓冲区
    CHECK_COMMAND(v4l2_reqbuf(clipper_id, MAX_BUFFER_COUNT));
    CHECK_COMMAND(v4l2_reqbuf(video_id, MAX_BUFFER_COUNT));

    // 分配视频缓冲区，并打印缓冲区地址
    printf("alloc video\n");
    struct nxp_vid_buffer bufs[MAX_BUFFER_COUNT];
    CHECK_COMMAND(alloc_buffers(ion_fd, MAX_BUFFER_COUNT, bufs, width, height, format));
    printf("vid_buf: %p, %p, %p, %p\n", bufs[0].virt[0], bufs[1].virt[0], bufs[2].virt[0], bufs[3].virt[0]);

    // 将缓冲区入队到视频设备，准备捕获
    int i;
    for (i = 0; i < MAX_BUFFER_COUNT; i++) {
      struct nxp_vid_buffer *buf = &bufs[i];
      printf("buf plane num: %d\n", buf->plane_num);
      CHECK_COMMAND(v4l2_qbuf(clipper_id, buf->plane_num, i, buf, -1, NULL));
    }

    // 启动视频流
    CHECK_COMMAND(v4l2_streamon(clipper_id));
    int out_index = 0;
    int out_dq_index = 0;
    int out_q_count = 0;
    bool started_out = false;
    int capture_index = 0;
    int count = 10000; // 设置捕获帧数，默认为10000

    // 主循环，进行视频捕获和处理
    if (argc >= 5)
      count = atoi(argv[3]);
    while (count >= 0) {
      struct nxp_vid_buffer *buf = &bufs[capture_index];
      CHECK_COMMAND(v4l2_dqbuf(clipper_id, buf->plane_num, &capture_index, NULL));

      // 将捕获到的缓冲区入队到另一个视频设备进行处理
      CHECK_COMMAND(v4l2_qbuf(video_id, buf->plane_num, out_index, buf, -1, NULL));

      out_q_count++;
      out_index++;
      out_index %= MAX_BUFFER_COUNT;

      // 如果尚未启动输出流，则启动
      if (!started_out) {
        CHECK_COMMAND(v4l2_streamon(video_id));
        started_out = true;
      }

      // 如果输出队列已满，从视频设备出队缓冲区
      if (out_q_count >= MAX_BUFFER_COUNT) {
        CHECK_COMMAND(v4l2_dqbuf(video_id, buf->plane_num, &out_dq_index, NULL));
        out_q_count--;
      }

      // 将处理后的缓冲区重新入队，准备下一次捕获
      CHECK_COMMAND(v4l2_qbuf(clipper_id, buf->plane_num, capture_index, buf, -1, NULL));
      count--;
    }

    // 停止视频流并退出
    CHECK_COMMAND(v4l2_streamoff(video_id));
    CHECK_COMMAND(v4l2_streamoff(clipper_id));
    v4l2_exit();
    close(ion_fd);
    return 0;


    return 0;
}
