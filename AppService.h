#ifndef APPSERVICE_H
#define APPSERVICE_H
#include"Dmamemcpy.h"
#include "fqmqttclient.h"
#include "SensorLogManager.h"
class AppService
{
public:
    AppService();
    //static DmaMemcpy*  dmaMemcpy();
    static QmqttClient& mqttService();
    static SensorLogManager * logManager();
};

#endif // APPSERVICE_H
