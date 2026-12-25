//
// Created by Robo_Start on 21.07.2026.
//
#include "CMC.h"

namespace {
    enum MotorTarget : uint8_t {
        MOTOR_RIGHT = 0,
        MOTOR_LEFT = 1,
        MOTOR_BOTH = 2
    };

    bool selectsRightMotor(int motor) {
        return motor == MOTOR_RIGHT || motor == MOTOR_BOTH;
    }

    bool selectsLeftMotor(int motor) {
        return motor == MOTOR_LEFT || motor == MOTOR_BOTH;
    }
}

void CMC::initSerials() {
    Serial.begin(115200);
    network.begin(9600);
    module.begin(9600);

    delay(100);

    JsonDocument doc;
    doc["task"] = static_cast<int>(INIT);

    JsonUtility::jsonToSerial(doc, Serial, false);
    JsonUtility::jsonToSerial(doc, network, false);
    JsonUtility::jsonToSerial(doc, module, false);
}

void CMC::setup() {
    debuggerLine.reserve(MAX_LINE_LENGTH);
    networkLine.reserve(MAX_LINE_LENGTH);
    moduleLine.reserve(MAX_LINE_LENGTH);

    rightWheel.begin();
    leftWheel.begin();

    initSerials();
}


void CMC::parseMain(const String &string, HardwareSerial &serialToSend) {
    JsonDocument doc;
    JsonUtility::jsonFromString(string, doc);

    if (doc["task"]) {
        const int task = doc["task"].as<int>();
        switch (task) {
            case ROBOT_STATUS: {
                JsonDocument docToSend;

                docToSend["task"] = ROBOT_STATUS;
                docToSend["debuggerConnected"] = debuggerConnected;
                docToSend["serialRelay"] = serialRelay;

                docToSend["networkSerialConnected"] = networkSerialConnected;
                if (networkSerialConnected) {
                    docToSend["wifiConnected"] = networkCard.getWifiConnected();
                } else {
                    docToSend["wifiConnected"] = nullptr;
                }
                if (networkCard.getWifiConnected()) {
                    docToSend["wifiSSID"] = networkCard.getWifiSSID();
                    docToSend["serverIp"] = networkCard.getServerIp().toString();
                    docToSend["robotId"] = networkCard.getRobotId();
                } else {
                    docToSend["wifiSSID"] = nullptr;
                    docToSend["serverIp"] = nullptr;
                    docToSend["robotId"] = nullptr;
                }
                docToSend["moduleSerialConnected"] = moduleSerialConnected;

                docToSend["rightWheelState"] = rightWheel.getState();
                docToSend["rightWheelMode"] = rightWheel.getStepperMode();
                docToSend["rightWheelDelay"] = rightWheel.getStepDelay();
                docToSend["rightWheelSteps"] = rightWheel.getStepsCount();

                docToSend["leftWheelState"] = leftWheel.getState();
                docToSend["leftWheelMode"] = leftWheel.getStepperMode();
                docToSend["leftWheelDelay"] = leftWheel.getStepDelay();
                docToSend["leftWheelSteps"] = leftWheel.getStepsCount();

                JsonUtility::jsonToSerial(docToSend, serialToSend, &serialToSend == &network);
                break;
            }
            case
            STOP: {
                const int motor = doc["motor"].as<int>();
                if (selectsRightMotor(motor)) rightWheel.stopStepper();
                if (selectsLeftMotor(motor)) leftWheel.stopStepper();
                break;
            }
            case FOR: {
                const int motor = doc["motor"].as<int>();
                const int steps = doc["stepsCount"].as<int>();
                if (selectsRightMotor(motor)) rightWheel.stepFor(steps);
                if (selectsLeftMotor(motor)) leftWheel.stepFor(steps);
                break;
            }
            case UNTIL: {
                const int motor = doc["motor"].as<int>();
                const bool backward = doc["backward"].as<bool>();
                if (selectsRightMotor(motor)) rightWheel.stepUntil(backward);
                if (selectsLeftMotor(motor)) leftWheel.stepUntil(backward);
                break;
            }
            case STATE: {
                const int motor = doc["motor"].as<int>();
                const bool state = doc["state"].as<bool>();
                if (selectsRightMotor(motor)) rightWheel.setState(state);
                if (selectsLeftMotor(motor)) leftWheel.setState(state);
                break;
            }
            case ENABLE: {
                const int motor = doc["motor"].as<int>();
                if (selectsRightMotor(motor)) rightWheel.enable();
                if (selectsLeftMotor(motor)) leftWheel.enable();
                break;
            }
            case DISABLE: {
                const int motor = doc["motor"].as<int>();
                if (selectsRightMotor(motor)) rightWheel.disable();
                if (selectsLeftMotor(motor)) leftWheel.disable();
                break;
            }
            default: {
                Serial.print("Unknown command: ");
                Serial.println(string);
                break;
            }
        }
    }
}

void CMC::parseDebugger(const String &string) {
    JsonDocument doc;
    JsonUtility::jsonFromString(string, doc);

    JsonDocument dbgDoc;
    dbgDoc["task"] = DEBUG;
    dbgDoc["from"] = "DEBUGGER";
    dbgDoc["payload"] = doc;
    serializeJson(dbgDoc, Serial);
    Serial.println();

    if (doc["task"]) {
        const int task = doc["task"].as<int>();
        switch (task) {
            case INIT: {
                debuggerConnected = true;
                break;
            }
            case MEMORY_READ: {
                JsonDocument result;
                result["task"] = MEMORY_READ;
                result["content"] = Memory::readMemory(static_cast<MemoryDataType>(doc["file"].as<int>()));
                JsonUtility::jsonToSerial(result, Serial, false);
                break;
            }
            case SEND_DEBUG_FROM_M: {
                parseModule(doc["payload"].as<String>());
                break;
            }
            case SEND_DEBUG_FROM_NC: {
                parseNetwork(doc["payload"].as<String>());
                break;
            }
            case SEND_DEBUG_TO_M: {
                JsonUtility::jsonToSerial(doc["payload"], module, false);
                break;
            }
            case SEND_DEBUG_TO_NC: {
                JsonUtility::jsonToSerial(doc["payload"], network, false);
                break;
            }
            default: {
                parseMain(string, Serial);
                break;
            }
        }
    }
}

void CMC::parseNetwork(const String &string) {
    JsonDocument doc;
    JsonUtility::jsonFromString(string, doc);

    JsonDocument dbgDoc;
    dbgDoc["task"] = DEBUG;
    dbgDoc["from"] = "NETWORK";
    dbgDoc["payload"] = doc;
    serializeJson(dbgDoc, Serial);
    Serial.println();

    if (doc["task"]) {
        const int task = doc["task"].as<int>();
        switch (task) {
            case INIT: {
                networkSerialConnected = true;
                networkCard.begin(
                    Memory::readMemory(SSID),
                    Memory::readMemory(PASSWORD),
                    Memory::readMemory(ID),
                    IPAddr(Memory::readMemory(SERVER_IP)),
                    static_cast<uint16_t>(Memory::readMemory(SERVER_PORT).toInt())
                );
                networkCard.reset();
                break;
            }
            case RESET: {
                networkCard.connect();
                break;
            }
            case CONNECT: {
                networkCard.connected();
                break;
            }
            case RECEIVE: {
                parseNetwork(doc["payload"].as<String>());
                break;
            }
            default: {
                parseMain(string, network);
                break;
            }
        }
    }
}

void CMC::parseModule(const String &string) {
    JsonDocument doc;
    JsonUtility::jsonFromString(string, doc);

    JsonDocument dbgDoc;
    dbgDoc["task"] = DEBUG;
    dbgDoc["from"] = "MODULE";
    dbgDoc["payload"] = doc;
    serializeJson(dbgDoc, Serial);
    Serial.println();

    if (doc["task"]) {
        const int task = doc["task"].as<int>();
        switch (task) {
            case INIT: {
                moduleSerialConnected = true;
                break;
            }
            default: {
                parseMain(string, module);
                break;
            }
        }
    }
}


void CMC::listenSerial(HardwareSerial &serial, String &line, void (CMC::*parser)(const String &)) {
    while (serial.available() > 0) {
        const char c = static_cast<char>(serial.read());
        if (c == '\n') {
            line.trim();
            if (line.length() > 0) {
                (this->*parser)(line);
            }
            line = "";
        } else if (c != '\r' && line.length() < MAX_LINE_LENGTH) {
            line += c;
        }
    }
}

void CMC::listenSerials() {
    listenSerial(Serial, debuggerLine, &CMC::parseDebugger);
    listenSerial(network, networkLine, &CMC::parseNetwork);
    listenSerial(module, moduleLine, &CMC::parseModule);
}

void CMC::loop() {
    listenSerials();

    rightWheel.doStep();
    leftWheel.doStep();
}
