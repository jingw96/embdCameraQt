#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <unistd.h>
#include <QDebug>
#include <QVBoxLayout>
#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    tcpSocket = new QTcpSocket(this);
    tcpSocket->connectToHost("192.168.100.192", 12345);
    if(tcpSocket->waitForConnected(5000))
    {
        //tcpSocket->write("hello server");
        qDebug()<<"success to establish server";
    }else{
        qDebug()<<"fail to establish server";
    }
    connect(tcpSocket, SIGNAL(disconnected()), this, SLOT(onSocketDisconnected()));
    connect(this,SIGNAL(sendToPc()),this,SLOT(sendToPcSlot()));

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
    label = new QLabel(this);
    hlayout = new QHBoxLayout(this);
    QWidget *toplabelWidget = new QWidget();
    QVBoxLayout *toplabelLayout = new QVBoxLayout(toplabelWidget);
    exit->setStyleSheet("QPushButton { border: none; ""outline: none;""}");
    QIcon exitIcon(":/new/prefix1/exit.png");
    exit->setIcon(exitIcon);

    toplabelLayout->setContentsMargins(0,0,0,0);
    toplabelLayout->addWidget(exit);
    toplabelWidget->setStyleSheet("background-color:black;");

    label->setStyleSheet("background-color:#828282;");

    hlayout->setContentsMargins(0,0,0,0);
    hlayout->addWidget(toplabelWidget,1);
    hlayout->addWidget(label, 9);

    QThread *thread = new QThread();
    vapi = VideoApiFactory::createVideoApi();
    vapi->moveToThread(thread);
    vapi->openVideo(1024,768);
    //vapi->myrun();
    QTimer *mytimer = new QTimer(this);
    connect(mytimer,SIGNAL(timeout()),this,SLOT(myslot()));
    mytimer->start();
    mainwidget->setLayout(hlayout);
    setCentralWidget(mainwidget);
    flag = 1;
    connect(thread, &QThread::started, vapi, &V4l2Api::myrun);
    connect(vapi, &V4l2Api::sendImage, this, &MainWindow::recvImage);
    thread->start();
    connect(exit,&QPushButton::clicked,this,&MainWindow::on_exit_clicked);
#else
    QGraphicsScene *scene = new QGraphicsScene(this);
    view = new QGraphicsView(scene, this);

    customWidget = new CustomWidget();
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    int screenWidth = screenGeometry.width();
    int screenHeight = screenGeometry.height();

    customWidget->resize(screenWidth, screenHeight);
    customWidget->showFullScreen();

    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    proxyWidget = scene->addWidget(customWidget);
    proxyWidget->setTransformOriginPoint(proxyWidget->boundingRect().center());
    proxyWidget->setZValue(100);

    lis3dh = new Lis3dhDevice();
    thread3dh = new QThread();
    lis3dh->moveToThread(thread3dh);
    connect(thread3dh, &QThread::started, lis3dh, &Lis3dhDevice::run);
    thread3dh->start();
    connect(lis3dh, &Lis3dhDevice::change180, [&](){
        if(!customWidget->is180){
            qDebug()<<"turn 180";
            this->view->rotate(180);
            update();
            customWidget->is180 = true;
            customWidget->is0 = true;
        }
    });
    connect(lis3dh, &Lis3dhDevice::change0, [&](){
        if(customWidget->is0){
            qDebug()<<"turn 0";
            this->view->rotate(180);
            update();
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
    connect(mytimer,SIGNAL(timeout()),this,SLOT(myslot()));
    mytimer->start();
    connect(thread,&QThread::started,customWidget->vapi,&V4l2Api::myrun);
    connect(customWidget->vapi, &V4l2Api::sendImage, this, &MainWindow::recvImage);
    connect(customWidget->vapi, &V4l2Api::sendImage, this, &MainWindow::sendToPcSlot);
    thread->start();
    connect(customWidget->exit,&QPushButton::clicked,this,&MainWindow::on_exit_clicked);

//    toPcThread = new QThread();
//    MainWindow* asend = new MainWindow();
//    asend->moveToThread(toPcThread);
//    connect(toPcThread,SIGNAL(&QThread::started),this,SLOT(sendToPcSlot(QImage)));
//    connect(toPcThread,SIGNAL(&QThread::finished),toPcThread,SLOT(&QThread::quit));
//    connect(this,SIGNAL(sendToPc(QImage)),toPcThread,SLOT(&QThread::started));
    // 设置 QGraphicsView 为中心控件或根据需要进行布局
    setCentralWidget(view);
#endif
}
#ifndef PLAT_S5P6818
//退出槽函数、界面退出的同时停止采集视频数据
void MainWindow::on_exit_clicked()
{
    flag = 0;
    disconnect(vapi, &V4l2Api::sendImage, this, &MainWindow::recvImage);
    label->clear();
    this->close();
    QApplication::quit();
}

//显示图像
void MainWindow::recvImage(QImage image)
{
    Saveimage = image;
    QPixmap mmp = QPixmap::fromImage(image);
#ifndef PLAT_S5P6818
    label->setPixmap(mmp);
#else
    label->setPixmap(mmp.scaled(label->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
#endif
    label->setScaledContents(true);
}

//显示清理，做刷新
void MainWindow::myslot()
{
    if(flag == 0)
    {
        label->clear();
    }
}
#else
//退出槽函数、界面退出的同时停止采集视频数据
void MainWindow::on_exit_clicked()
{
    customWidget->flag = 0;
    disconnect(customWidget->vapi, &V4l2Api::sendImage, this, &MainWindow::recvImage);
    customWidget->label->clear();
    this->close();
    QApplication::quit();
}

//显示图像
void MainWindow::recvImage(QImage image)
{
    customWidget->Saveimage = image;
    QPixmap mmp = QPixmap::fromImage(image);
#ifndef PLAT_S5P6818
    label->setPixmap(mmp);
#else
    customWidget->label->setPixmap(mmp.scaled(customWidget->label->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
#endif
    customWidget->label->setScaledContents(true);
   // qDebug()<<"send image recvImage";
   // send image to pc signal

//    emit sendToPc(image);
//    sendToPcSlot(image);

}
//显示清理，做刷新
void MainWindow::myslot()
{
    if(customWidget->flag == 0)
    {
        customWidget->label->clear();
    }
}
#endif
MainWindow::~MainWindow()
{
    delete hlayout;
    delete topLabel;
    delete label;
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

// send image to pc
void MainWindow::sendToPcSlot(QImage image)
{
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
    if (tcpSocket->state() != QAbstractSocket::UnconnectedState) {
        tcpSocket->disconnectFromHost();
    }
    tcpSocket->connectToHost("192.168.100.192", 12345);
    if(tcpSocket->waitForConnected(5000))
    {
        //tcpSocket->write("hello server");
        qDebug()<<"success to re-establish server";
    }else{
        qDebug()<<"fail to re-establish server";
    }
}




