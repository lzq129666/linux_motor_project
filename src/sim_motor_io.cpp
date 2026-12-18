#include "motor_io.h"
#include "sim_motor_io.h"

SimMotorIO::SimMotorIO(double max_rpm = 1500.0,
                    double kp = 0.02,
                    double ki = 0.1,
                    double kd = 0.01):sim_(max_rpm, 0.5),pid_(kp, ki, kd){}

bool SimMotorIO::connect(){
    return true;
}

bool SimMotorIO::setTargetSpeed(double rpm){
    if (rpm < 0.0 || rpm > 1500.0) {
        return false;
    }
    target_rpm_ = rpm;
    running_ = true;
    return true;
}

bool SimMotorIO::getActualSpeed(double& rpm){
    rpm = sim_.getSpeed();
    return true;
}

void SimMotorIO::stop()
{
    running_ = false;
    target_rpm_ = 0.0;
    last_output_ = 0.0;
    pid_.reset();
}

void SimMotorIO::update(double dt)
{
    if (running_) {
        last_output_ = pid_.update(target_rpm_, sim_.getSpeed(), dt);
    } else {
        last_output_ = 0.0;
    }
    sim_.setControlOutput(last_output_);
    sim_.update(dt);
}

void SimMotorIO::setLoad(double load_rpm)
{
    sim_.setLoad(load_rpm);
}

double SimMotorIO::getControlOutput() const
{
    return last_output_;
}