#-------------------------------------------------
#
# Project created by QtCreator 2024-04-28T10:09:19
#
#-------------------------------------------------

#QT       += core gui
#QT       += core gui network websockets opengl
QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = Acquisition_card_adc
TEMPLATE = app

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0


SOURCES += \
        main.cpp \
        mainwindow.cpp \
    util/AppConfig.cpp \
    util/AppLog.cpp \
    util/ClickSlider.cpp \
    util/HitTimer.cpp \
    util/IniFileUtil.cpp \
    util/JsonUtil.cpp \
    util/LimitFileDialog.cpp \
    util/QFileUtil.cpp \
    util/QJsonUtil.cpp \
    util/QPath.cpp \
    util/QSettingsShim.cpp \
    util/QStringUtil.cpp \
    util/qtfilecopier.cpp \
    util/QtGlobalMutex.cpp \
    util/QtHelper.cpp \
    util/QtTimeUtil.cpp \
    util/QWidgetText.cpp \
    util/QWidgetUtil.cpp \
    util/ResizeWidget.cpp \
    util/TextCodecUtil.cpp \
    util/Validators.cpp \
    AppConfigUtil.cpp \
    AppConst.cpp \
    AppDir.cpp \
    Application.cpp \
    NtpService.cpp \
    NtpSynchro.cpp \
    SettingArchive.cpp \
    NetworkConf.cpp \
    NetworkUtil.cpp \
    CmdProcess.cpp \
    mqtthandle.cpp \
    AdcHandle.cpp \
    ring_buffer.cpp \
    fqmqttclient.cpp \
    DmaMemcpy.cpp \
    AppService.cpp \
    TCPServer.cpp \
    tcphandlethread.cpp \
    UdpMessageHandle.cpp \
    AD4134.cpp \
    zigbeedatahandle.cpp \
    JsonFileHandle.cpp \
    BuleTooth.cpp \
    BleHandle.cpp \
    Uart458client.cpp \
    QHttpClient.cpp \
    Uart485Server.cpp \
    uartConfig4g5g.cpp \
    DmaAndadhandle.cpp \
    cJSON.c \
    ad713x.cpp \
    fpgai2c.cpp \
    i2cctrl.cpp \
    spihandle.cpp \
    uartsignalacq.cpp \
    comm.c \
    modbusrtu.cpp \
    triggerringbuffer.cpp \
    SensorLogManager.cpp \
    algorithms/time_domain_algorithm.cpp \
    algorithms/third_octave_algorithm.cpp \
    algorithms/realtime_algorithm.cpp \
    algorithms/psychoacoustic_algorithm.cpp \
    algorithms/fast_algorithm.cpp \
    fft_manager.cpp \
    algorithms/dt_fftw3_list.c \
    algorithms/dt_fftw3.c \
    algorithms/KeyPhaseAnalyzer.cpp

HEADERS += \
        mainwindow.h \
    freqxtype.h \
    util/AppConfig.h \
    util/AppLog.h \
    util/ClickSlider.h \
    util/HexString.h \
    util/HitTimer.h \
    util/IniFileUtil.h \
    util/JsonUtil.h \
    util/LimitFileDialog.h \
    util/QFileUtil.h \
    util/QJsonUtil.h \
    util/QPath.h \
    util/QSafeStr.h \
    util/QSettingsShim.h \
    util/QStringUtil.h \
    util/QtFileCopier \
    util/qtfilecopier.h \
    util/QtGlobalMutex.h \
    util/QtHelper.h \
    util/QtTimeUtil.h \
    util/QTypeNames.h \
    util/QVariantCast.h \
    util/QWidgetText.h \
    util/QWidgetUtil.h \
    util/ResizeWidget.h \
    util/TextCodecUtil.h \
    util/TStringJoiner.h \
    util/TypeNames.h \
    util/Validators.h \
    freqxtype.h \
    mainwindow.h \
    AppConfigUtil.h \
    AppConst.h \
    AppDir.h \
    Application.h \
    Acquisitiontype.h \
    NtpService.h \
    NtpSynchro.h \
    SettingArchive.h \
    NetworkConf.h \
    NetworkUtil.h \
    CmdProcess.h \
    mqtthandle.h \
    AdcHandle.h \
    ring_buffer.h \
    fqmqttclient.h \
    AppService.h \
    Dmamemcpy.h \
    TCPServer.h \
    tcphandlethread.h \
    UdpMessageHanlde.h \
    AD4134.h \
    ad713x.h \
    zigbeedatahandle.h \
    JsonFileHandle.h \
    BuleTooth.h \
    BleHandle.h \
    Uart458client.h \
    QHttpClient.h \
    ThreadSafeMultiVector.h \
    Uart485Server.h \
    uartConfig4g5g.h \
    DmaAndadhandle.h \
    cJSON.h \
    ad713x.h \
    fpgai2c.h \
    i2cctrl.h \
    spihandle.h \
    uartsignalacq.h \
    comm.h \
    modbusrtu.h \
    modbustype.h \
    triggerringbuffer.h \
    SensorLogManager.h \
    algorithms/time_domain_algorithm.h \
    algorithms/third_octave_algorithm.h \
    algorithms/realtime_algorithm.h \
    algorithms/psychoacoustic_algorithm.h \
    algorithms/fast_algorithm.h \
    algorithms/aweighting_algorithm.h \
    fft_manager.h \
    algorithms/dt_fftw3.h \
    algorithms/KeyPhaseAnalyzer.h

FORMS += \
        mainwindow.ui

PROJECT_ROOT=$$PWD
#../Acquisition_card
COMN_DIR=$${PROJECT_ROOT}/comn
THIRD_PARTY=$${PROJECT_ROOT}/third_party
INCLUDEPATH += $${PROJECT_ROOT}/util/
INCLUDEPATH += $${THIRD_PARTY}/qmqtt/
#INCLUDEPATH += $${THIRD_PARTY}/qmqtt/QtMqtt
LIBS +=  -L$${THIRD_PARTY}/qmqtt/lib/ -lQt5Mqtt
INCLUDEPATH += $${THIRD_PARTY}/jsoncpp/include/
LIBS +=  -L$${THIRD_PARTY}/jsoncpp/lib/ -ljsoncpp
INCLUDEPATH += $${THIRD_PARTY}/WpaClient/include/
LIBS +=  -L$${THIRD_PARTY}/WpaClient/lib/ -lWpaClient
INCLUDEPATH += $${THIRD_PARTY}/NetConfig/include/
LIBS +=  -L$${THIRD_PARTY}/NetConfig/lib/ -lNetConfig
INCLUDEPATH += $${THIRD_PARTY}/Integral/include/
LIBS += $${THIRD_PARTY}/Integral/lib/libIntegral.a -lm
#LIBS +=  -L$${THIRD_PARTY}/Integral/lib/ -lIntegral -lm
INCLUDEPATH += $${THIRD_PARTY}/displacement/include/
LIBS +=  -L$${THIRD_PARTY}/displacement/lib/ -ldisplacement -lm
INCLUDEPATH += $${THIRD_PARTY}/modbus/include/modbus
LIBS +=  -L$${THIRD_PARTY}/modbus/lib/ -lmodbus
INCLUDEPATH += $${COMN_DIR}/include
LIBS += -L$${COMN_DIR}/lib/ -lcomn
#LIBS += -L$${PROJECT_ROOT}/lib/
INCLUDEPATH += $${THIRD_PARTY}/fftw/include/
LIBS += -L$${THIRD_PARTY}/fftw/lib/ -lfftw3f -lfftw3 -lfftw3_threads -lm -lpthread

target.path = /userdata/dma/qt
INSTALLS += target
CONFIG += debug
