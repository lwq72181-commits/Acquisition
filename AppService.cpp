#include "AppService.h"
#include "Application.h"
static Application* getApp()
{
    return (Application*)Application::instance();
}

AppService::AppService()
{

}

//DmaMemcpy* AppService::dmaMemcpy()
//{
//    //return getApp()->dmaMemcpy();
//}

QmqttClient& AppService::mqttService()
{
    Application* app = (Application*)QApplication::instance();
    return app->mqttService();
}

SensorLogManager * AppService::logManager()
{
    return getApp()->logManager();
}


