#pragma once
#include "motor_io.h"
#include "motor_simulator.h"
#include "pid_controller.h"

class ISimMotorIO : public IMotorIO{
public:
    virtual ~ISimMotorIO() override = default;

    virtual void update(double dt) = 0;
    virtual void setLoad(double load) = 0;
    virtual double getControlOutput() const = 0;
};

class SimMotorIO : public ISimMotorIO{
public:
    SimMotorIO(double max_rpm = 1500.0,
               double kp = 0.02,
               double ki = 0.1,
               double kd = 0.01);
    
    bool connect() override;
    bool setTargetSpeed(double rpm) override;
    bool getActualSpeed(double &rpm) override;
    void stop() override;

    void update(double dt) override;
    void setLoad(double rpm) override;
    double getControlOutput() const override;

private:
    MotorSimulator sim_;
    PID_Controller pid_;
    double last_output_ = 0.0;
    double target_rpm_ = 0.0;
    bool running_ = false;
};