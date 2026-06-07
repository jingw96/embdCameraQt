#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <unistd.h>
#include <utility>
#include <QDebug>
#include <QVBoxLayout>

const char *MainWindow::kTcpHost = "192.168.100.192";
const quint16 MainWindow::kTcpPort = 12345;
const char app_version[] = "1.2";

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    qDebug << "-------- embdCameraQt: " << app_version << " -------";

    tcpSocket = new QTcpSocket(this);
    tcpReconnectTimer = new QTimer(this);
    tcpReconnectTimer->setSingleShot(true);
    tcpRetryIndex = 0;
    tcpReconnectScheduled = false;
    tcpWasConnected = false;

    connect(tcpSocket, &QTcpSocket::connected, this, &MainWindow::onTcpConnected);
    connect(tcpSocket, static_cast<void (QAbstractSocket::*)(QAbstractSocket::SocketError)>(&QAbstractSocket::error),
            this, &MainWindow::onTcpConnectError);
    connect(tcpSocket, &QTcpSocket::disconnected, this, &MainWindow::onSocketDisconnected);
    connect(tcpReconnectTimer, &QTimer::timeout, this, &MainWindow::onTcpReconnectTimeout);

    tryConnectTcp();

#ifndef PLAT_S5P6818
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    int screenWidth = screenGeometry.width();
    int screenHeight = screenGeometry.height();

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

    QThread *thread = new QThread();
    vapi = VideoApiFactory::createVideoApi();
    vapi->moveToThread(thread);
    vapi->openVideo(1024, 768);
    //vapi->myrun();
    QTimer *mytimer = new QTimer(this);
    connect(mytimer, SIGNAL(timeout()), this, SLOT(myslot()));
    mytimer->start();
    mainwidget->setLayout(hlayout);
    setCentralWidget(mainwidget);
    flag = 1;
    connect(thread, &QThread::started, vapi, &V4l2Api::myrun);
    connect(vapi, &V4l2Api::sendImage, this, &MainWindow::recvImage);
    thread->start();
    connect(exit,&QPushButton::clicked,this,&MainWindow::on_exit_clicked);
#else
    customWidget = new CustomWidget();
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    int screenWidth = screenGeometry.width();
    int screenHeight = screenGeometry.height();

    customWidget->resize(screenWidth, screenHeight);
    customWidget->showFullScreen();

    lis3dh = new Lis3dhDevice();
    thread3dh = new QThread();
    lis3dh->moveToThread(thread3dh);
    connect(thread3dh, &QThread::started, lis3dh, &Lis3dhDevice::run);
    thread3dh->start();
    connect(lis3dh, &Lis3dhDevice::change180, [&](){
        if(!customWidget->is180){
            qDebug()<<"turn 180";
            customWidget->videoWidget->setRotation(180);
            customWidget->is180 = true;
            customWidget->is0 = true;
        }
    });
    connect(lis3dh, &Lis3dhDevice::change0, [&](){
        if(customWidget->is0){
            qDebug()<<"turn 0";
            customWidget->videoWidget->setRotation(0);
            customWidget->is180 = false;
            customWidget->is0 = false;
        }
    });
    // 连接按钮的信号和槽函数
    QThread *thread = new QThread();
    customWidget->vapi->moveToThread(thread);
    customWidget->vapi->openVideo(1024,768);//1024 768
    //vapi->myrun();
    QTimer *mytimer = new QTimer(this);
    connect(mytimer, SIGNAL(timeout()), this, SLOT(myslot()));
    mytimer->start();
    connect(thread, &QThread::started, customWidget->vapi, &V4l2Api::myrun);
    connect(customWidget->vapi, &V4l2Api::sendImage, this, &MainWindow::recvImage);
    connect(customWidget->vapi, &V4l2Api::sendImage, this, &MainWindow::sendToPcSlot);
    thread->start();
    connect(customWidget->exit, &QPushButton::clicked, this, &MainWindow::on_exit_clicked);

    setCentralWidget(customWidget);
#endif
}
#ifndef PLAT_S5P6818
//退出槽函数、界面退出的同时停止采集视频数据
void MainWindow::on_exit_clicked()
{
    flag = 0;
    disconnect(vapi, &V4l2Api::sendImage, this, &MainWindow::recvImage);
    videoWidget->clearFrame();
    this->close();
    QApplication::quit();
}

//显示图像
void MainWindow::recvImage(QImage image)
{
    Saveimage = image;
    videoWidget->setFrame(std::move(image));
}

//显示清理，做刷新
void MainWindow::myslot()
{
    if (flag == 0)
    {
        videoWidget->clearFrame();
    }
}
#else
//退出槽函数、界面退出的同时停止采集视频数据
void MainWindow::on_exit_clicked()
{
    customWidget->flag = 0;
    disconnect(customWidget->vapi, &V4l2Api::sendImage, this, &MainWindow::recvImage);
    customWidget->videoWidget->clearFrame();
    this->close();
    QApplication::quit();
}

//显示图像
void MainWindow::recvImage(QImage image)
{
    customWidget->Saveimage = image;
    customWidget->videoWidget->setFrame(std::move(image));
}
//显示清理，做刷新
void MainWindow::myslot()
{
    if(customWidget->flag == 0)
    {
        customWidget->videoWidget->clearFrame();
    }
}
#endif
MainWindow::~MainWindow()
{
    delete hlayout;
    delete topLabel;
    delete videoWidget;
    delete pick;
    delete exit;
    delete vapi;
    if(tcpSocket->isOpen())
    {
        tcpSocket->close();
        delete tcpSocket;
    }
    delete ui;
}

void MainWindow::tryConnectTcp()
{
    if (tcpSocket->state() == QAbstractSocket::ConnectedState
        || tcpSocket->state() == QAbstractSocket::ConnectingState) {
        return;
    }

    if (tcpSocket->state() != QAbstractSocket::UnconnectedState) {
        tcpSocket->abort();
    }

    qDebug() << "trying to connect tcp server" << kTcpHost << kTcpPort;
    tcpSocket->connectToHost(kTcpHost, kTcpPort);
}

void MainWindow::scheduleTcpReconnect()
{
    if (tcpReconnectScheduled
        || tcpSocket->state() == QAbstractSocket::ConnectedState) {
        return;
    }

    static const int kRetryDelaysSec[] = {2, 4, 8, 16， 32};
    const int delaySec = kRetryDelaysSec[qBound(0, tcpRetryIndex, 4)];

    tcpReconnectScheduled = true;
    qDebug() << "tcp reconnect in" << delaySec << "seconds (retry index" << tcpRetryIndex << ")";
    tcpReconnectTimer->start(delaySec * 1000);

    if (tcpRetryIndex < 4) {
        ++tcpRetryIndex;
    }
}

void MainWindow::onTcpConnected()
{
    tcpReconnectTimer->stop();
    tcpReconnectScheduled = false;
    tcpRetryIndex = 0;
    tcpWasConnected = true;
    qDebug() << "success to establish server";
}

void MainWindow::onTcpConnectError(QAbstractSocket::SocketError socketError)
{
    Q_UNUSED(socketError);
    if (tcpSocket->state() == QAbstractSocket::ConnectedState
        || tcpSocket->state() == QAbstractSocket::ConnectingState) {
        return;
    }
    qDebug() << "fail to establish server:" << tcpSocket->errorString();
    scheduleTcpReconnect();
}

void MainWindow::onSocketDisconnected()
{
    qDebug() << "tcp server disconnected";
    if (tcpWasConnected) {
        tcpRetryIndex = 0;
        tcpWasConnected = false;
        scheduleTcpReconnect();
        return;
    }

    if (!tcpReconnectScheduled
        && tcpSocket->state() != QAbstractSocket::ConnectedState) {
        scheduleTcpReconnect();
    }
}

void MainWindow::onTcpReconnectTimeout()
{
    tcpReconnectScheduled = false;
    tryConnectTcp();
}

// send image to pc
void MainWindow::sendToPcSlot(QImage image)
{
    if (tcpSocket->state() != QAbstractSocket::ConnectedState) {
        return;
    }

    QByteArray imageData;
    QBuffer buffer(&imageData);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "JPEG", 60);
    buffer.close();

    QByteArray sizeData;
    QDataStream sizeStream(&sizeData, QIODevice::WriteOnly);
    sizeStream << static_cast<quint32>(imageData.size());

    tcpSocket->write(sizeData);
    tcpSocket->write(imageData);
    tcpSocket->flush();
    qDebug()<<"send image to pc:"<<image.size();
}

void MainWindow::on_disconnectButton_clicked()
{
    tcpReconnectTimer->stop();
    tcpReconnectScheduled = false;
    tcpRetryIndex = 0;
    tcpWasConnected = false;
    if (tcpSocket->state() != QAbstractSocket::UnconnectedState) {
        tcpSocket->abort();
    }
    tryConnectTcp();
}




