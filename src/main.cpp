#define DEBUG_MODE

#include <Arduino.h>
#include <CMC.h>
#include <CMStepper.h>

static constexpr uint8_t
        STEPPER_1_CLK = OUT7,
        STEPPER_1_CW = OUT8,

        STEPPER_2_CLK = IN7,
        STEPPER_2_CW = IN8;

CMC *cmc;
bool isInit = false;

void setup() {
  cmc = new CMC(
      Serial1, Serial2,
      CMStepper(STEPPER_1_CW, STEPPER_1_CLK, false
      ),
      CMStepper(STEPPER_2_CW, STEPPER_2_CLK, true
      )
  );
}

void loop() {
  if (!isInit) {
    cmc->setup();
    isInit = true;
  } else {
    cmc->loop();
  }
}