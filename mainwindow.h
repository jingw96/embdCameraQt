#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "hal_v4l2api.h"
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QScreen>
#include <QWidget>
#include <QCamera>  //导入摄像头类
#include <QCameraInfo>  //摄像头信息类
#include <QCameraViewfinder>  //取景器类
#include <QCameraImageCapture>  //捕获类
#include <QCameraViewfinderSettings>  //摄像头设置类
#include <QTimer>
#include <QThread>
#include <QGuiApplication>
#include "lis3dhdevice.h"
#include "videoopenglwidget.h"
#include <QDebug>

#include <QTcpSocket>
#include <QByteArray>
#include <QAbstractSocket>
#include <QDebug>
#include <QDataStream>
#include <QBuffer>


QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE
class CustomWidget;
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
//    void on_pick_clicked();
    void on_exit_clicked();
    void recvImage(QImage image);
    void myslot();
    void on_disconnectButton_clicked();
    void onTcpConnected();
    void onTcpConnectError(QAbstractSocket::SocketError socketError);
    void onSocketDisconnected();
    void onTcpReconnectTimeout();

    void sendToPcSlot(QImage);

private:
    void tryConnectTcp();
    void scheduleTcpReconnect();

    static const char *kTcpHost;
    static const quint16 kTcpPort;

    Ui::MainWindow *ui;
    V4l2Api *vapi;
    QImage Saveimage;
    int flag;
    QHBoxLayout *hlayout;
    QLabel *topLabel;
    VideoOpenGLWidget *videoWidget;
    QLabel * lowLabel;
    QPushButton *pick;
    QPushButton *exit;

    CustomWidget *customWidget;
    Lis3dhDevice *lis3dh;
    QThread *thread3dh;

    QTcpSocket *tcpSocket;
    QTimer *tcpReconnectTimer;
    int tcpRetryIndex;
    bool tcpReconnectScheduled;
    bool tcpWasConnected;
    QThread *toPcThread;
};

class CustomWidget : public QMainWindow {
  Q_OBJECT
public:
  CustomWidget(QWidget *parent = nullptr) : QMainWindow(parent) {

      QWidget *mainwidget = new QWidget();
      mainwidget->setStyleSheet("background-color:black;");
      mainwidget->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
      pick = new QPushButton(this);
      exit = new QPushButton(this);
      videoWidget = new VideoOpenGLWidget(this);
      hlayout = new QHBoxLayout(this);
      QWidget *toplabelWidget = new QWidget();
      QVBoxLayout *toplabelLayout = new QVBoxLayout(toplabelWidget);
      exit->setStyleSheet("QPushButton { border: none; ""outline: none;""}");
      QIcon exitIcon(":/new/prefix1/exit.png");
      exit->setIcon(exitIcon);

      toplabelLayout->setContentsMargins(0,0,0,0);
      toplabelLayout->addWidget(exit);
      toplabelWidget->setStyleSheet("background-color:black;");

      hlayout->setContentsMargins(0,0,0,0);
      hlayout->addWidget(toplabelWidget,1);
      hlayout->addWidget(videoWidget, 9);

      vapi = VideoApiFactory::createVideoApi();
      mainwidget->setLayout(hlayout);
      setCentralWidget(mainwidget);
      flag = 1;


  }
  V4l2Api *vapi;
  QImage Saveimage;
  int flag;
  QHBoxLayout *hlayout;
  QLabel *topLabel;
  VideoOpenGLWidget *videoWidget;
  QLabel * lowLabel;
  QPushButton *pick;
  QPushButton *exit;
  bool is180 = false;
  bool is0 = false;

};
#endif // MAINWINDOW_H
