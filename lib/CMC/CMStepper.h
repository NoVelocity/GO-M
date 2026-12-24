#ifndef CMSTEPPER_H
#define CMSTEPPER_H

#include <Arduino.h>
#include <AccelStepper.h>

enum CMStepperMode {
    MODE_STOP = 0,
    MODE_FOR = 1,
    MODE_UNTIL = 2
};

class CMStepper {
public:
    static constexpr int DEFAULT_STEP_DELAY = 5;

private:
    AccelStepper motor;

    bool state = false;

    CMStepperMode mode = MODE_STOP;
    long targetPosition = 0;
    int stepsCount = 0;
    int stepDelay = DEFAULT_STEP_DELAY;

    float maxSpeed = 1000.0f / DEFAULT_STEP_DELAY;
    float acceleration = 500.0f;

    void updateSpeed();

    bool reverse;

public:
    // TB6600: DIR (pinCW), STEP (pinCLK)
    CMStepper(uint8_t pinCW,
              uint8_t pinCLK,
              bool reverse);

    void begin();

    void enable();
    void disable();
    void switchState();
    bool getState() const;
    void setState(bool newState);

    void setDirectionInverted(bool inverted);

    void setStepDelay(int newDelay);
    int getStepDelay() const;
    void resetStepDelay();

    void setMaxSpeed(float speed);
    float getMaxSpeed() const;

    void setAcceleration(float value);
    float getAcceleration() const;

    void stepFor(int stepCount);
    void stepUntil(bool isBackwardDirection);

    CMStepperMode getStepperMode() const;
    int getStepsCount() const;
    int getStepsCountAbsolute() const;

    void stopStepper();
    void doStep();

    long currentPosition() const;
    void setCurrentPosition(long position);
};

#endif // CMSTEPPER_H
