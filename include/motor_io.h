#pragma once

class IMotorIO{
public :
    virtual ~IMotorIO() = default;
    //连接
    virtual bool connect() = 0;
    //设置目标转速
    virtual bool setTargetSpeed(double rpm) = 0;
    //获取实际转速
    virtual bool getActualSpeed(double& rpm) = 0;
    //停止
    virtual void stop() = 0;
};
