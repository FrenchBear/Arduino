// Newt_HA
// Shows HA information on Newt screen
//
// 2023-10-20   PV
// 2023-12-28   PV      Added a third page with Temp Terrasse N, Terrasse S and Balcon
// 2024-01-04   PV      Fixed Month bug

//===================LIBRARIES DEFINITIONS========================================
#include "FS.h"
#include "SPIFFS.h"
/* You only need to format SPIFFS the first time you run a
   test or else use the SPIFFS plugin to create a partition
   https://github.com/me-no-dev/arduino-esp32fs-plugin */
#define FORMAT_SPIFFS_IF_FAILED true
#include <Newt_Display.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SharpMem.h>

#include <WiFi.h>
#include <WiFiClientSecure.h>

#include <MQTT.h> //https://github.com/256dpi/arduino-mqtt
// #include <PubSubClient.h>

#include <ArduinoJson.h>

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/touch_pad.h"
#include "esp_log.h"

//===================FONT AND DISPLAY MANAGEMENT==============================
#include <Newt_Fonts/Newt_Font_Lookup.h>
#include <Newt_Fonts/FreeSansBold50pt7b.h>
#include <Newt_Fonts/FreeSansBold24pt7b.h>
#include <Newt_Fonts/FreeSansBold12pt7b.h>
#include <Newt_Fonts/FreeSans12pt7b.h>
#include <Newt_Fonts/FreeSans9pt7b.h>
#include <Newt_Fonts/FreeSansBold9pt7b.h>

//===================DISPLAY DEFINITIONS========================================
#define displayOrientation 2
RTC_DATA_ATTR int TEXTCOLOR = 0;
RTC_DATA_ATTR int BGCOLOR = 1;
int displayWidth;
int displayHeight;
int displayRefreshHeight = 180;
int displayMarginW = 16;
int displayMarginH = 8;
int16_t xP, yP;
uint16_t w, h;
int displayMode = 0;

//===================BUZZER DEFINITIONS========================================
#define BUZZER_SETUP_FREQUENCY 1000
#define BEEP_DUTY_CYCLE 100
#define BEEP_FREQUENCY 3000
#define BUZZER_CHANNEL 0
#define BUZZER_RESOLUTION 8

//===================PIN DEFINITIONS========================================
#define SDA 33
#define SCL 34

// SHARP_DISPLAY PINS
#define SHARP_SCK 36
#define SHARP_MOSI 35
#define SHARP_SS 38

#define RTC_PIN 16
#define RTC_PIN_NAME GPIO_NUM_16
#define RTC_BITMASK 0x10000 // 2^16

#define WAKE_PIN 1
#define WAKE_PIN_NAME GPIO_NUM_1

#define BUTTON_A 14
#define BUTTON_A_NAME GPIO_NUM_14
#define BUTTON_A_TOUCH_NAME TOUCH_PAD_NUM14

#define BUTTON_B 13
#define BUTTON_B_NAME GPIO_NUM_13
#define BUTTON_B_TOUCH_NAME TOUCH_PAD_NUM13

#define BUTTON_C 12
#define BUTTON_C_NAME GPIO_NUM_12
#define BUTTON_C_TOUCH_NAME TOUCH_PAD_NUM12

#define BUTTON_D 11
#define BUTTON_D_NAME GPIO_NUM_11
#define BUTTON_D_TOUCH_NAME TOUCH_PAD_NUM11

#define BUTTON_E 10
#define BUTTON_E_NAME GPIO_NUM_10
#define BUTTON_E_TOUCH_NAME TOUCH_PAD_NUM10

#define BUTTON_F 9
#define BUTTON_F_NAME GPIO_NUM_9
#define BUTTON_F_TOUCH_NAME TOUCH_PAD_NUM9

#define PAD_ONE 5
#define PAD_ONE_NAME GPIO_NUM_5
#define PAD_ONE_TOUCH_NAME TOUCH_PAD_NUM5

#define PAD_TWO 6
#define PAD_TWO_NAME GPIO_NUM_6
#define PAD_TWO_TOUCH_NAME TOUCH_PAD_NUM6

#define PAD_THREE 7
#define PAD_THREE_NAME GPIO_NUM_7
#define PAD_THREE_TOUCH_NAME TOUCH_PAD_NUM7

#define PAD_FOUR 8
#define PAD_FOUR_NAME GPIO_NUM_8
#define PAD_FOUR_TOUCH_NAME TOUCH_PAD_NUM8

#define TOUCH_BUTTON_NUM 10
static const touch_pad_t button[TOUCH_BUTTON_NUM] = {
    BUTTON_A_TOUCH_NAME,
    BUTTON_B_TOUCH_NAME,
    BUTTON_C_TOUCH_NAME,
    BUTTON_D_TOUCH_NAME,
    BUTTON_E_TOUCH_NAME,
    BUTTON_F_TOUCH_NAME,
    PAD_ONE_TOUCH_NAME,
    PAD_TWO_TOUCH_NAME,
    PAD_THREE_TOUCH_NAME,
    PAD_FOUR_TOUCH_NAME};

#define BUZZER 15
#define BUZZER_NAME GPIO_NUM_15

#define SPKR_CTRL 18
#define SPKR_CTRL_NAME GPIO_NUM_18

#define LBO 39
#define LBO_NAME GPIO_NUM_39

#define CHRG_STAT 21
#define CHRG_STAT_NAME GPIO_NUM_21

#define USB_IN 17
#define USB_IN_NAME GPIO_NUM_17
#define USB_BITMASK 0x20000 // 2^17

// Home Assistant
//=================== Home Assistant Variables =========================

String HADate;
double TInt;
double TExt;
int HInt;
int HExt;
int PExt;
int VA;
int NbL;
int NbF;
int NbV;
int NbvF;
int NbvV;
int CO2;
int QAir;
double TETN, TETS, TEB;
double TCS;
// double TMH, TMB;
//  WiFi
const char *ssid = "NUAGEN6_2";
const char *password = "glockenspiel";

// For on2ha
const char *MQTTServer = "192.168.1.25";
const char *MQTTUser = "flytox";
const char *MQTTPassword = "M0squ1tt0!K1ll3r$";
const char *MQTTTopic = "PVHome/HAStatus";

//===================INITALIZATION========================================
#include "buttonFunctions.h"

RV3028 rtc;
Adafruit_SharpMem display(SHARP_SCK, SHARP_MOSI, SHARP_SS, 400, 240);
WiFiClient net;
MQTTClient clientHA(2000);
// PubSubClient clientHA2(net);

// RTC_DATA_ATTR for the next 3 ??
char uniqId[40];
char savedSSID[129];
char savedIP[40];

void setup()
{

    Serial.begin(115200);

    // setup I2C
    Wire.begin(SDA, SCL);

    // start RTC - NOTE RTC Begin is important. The RTC sends a 1 HZ pulse to the display to stop screen burn-in
    if (rtc.begin() == false)
    {
        Serial.println("RTC CHECK - FAILED");
        display.refresh();
        while (1)
            ;
    }

    // start & clear the display---------------------------------------------------------------------
    display.begin();
    display.setRotation(displayOrientation);

    displayWidth = display.width();
    displayHeight = display.height();

    display.fillScreen(BGCOLOR);
    display.setTextColor(TEXTCOLOR);

    int startX = displayMarginW / 2;
    int startY = displayMarginH * 2 + 10;

    ConnectWiFi();

    display.setCursor(startX, startY);
    display.setFont(&FreeSansBold12pt7b);
    display.print("TOUCH ANY PAD");

    display.refresh();

    // Start task to read values by pads---------------------------------------------------------------------
    xTaskCreate(&touchpad_check_value, "touchpad_check_value", 2048, NULL, 5, NULL);
    setupTouchPadWhileAwake();

    // setup Buzzer---------------------------------------------------------------------
    pinMode(SPKR_CTRL, OUTPUT);
    ledcSetup(BUZZER_CHANNEL, BUZZER_SETUP_FREQUENCY, BUZZER_RESOLUTION);
    ledcAttachPin(BUZZER, BUZZER_CHANNEL);
}

void TraceMsgXY(int X, int Y, const char *s)
{
    display.setCursor(X, Y);
    display.setFont(&FreeSans9pt7b);
    // display.fillRect(X, Y, 400-X, 12, TEXTCOLOR);
    display.print(s);
    display.refresh();
}

int YMsg = 50;
void TraceMsg(const char *s)
{
    if (YMsg > 220)
    {
        YMsg = 50;
        display.fillScreen(BGCOLOR);
        display.setTextColor(TEXTCOLOR);
    }
    TraceMsgXY(10, YMsg, s);
    YMsg += 20;
}

void ConnectWiFi()
{
    TraceMsg("Connecting WiFi");
    byte mac[6];
    WiFi.macAddress(mac);
    sprintf(uniqId, "newt%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    // Connecting WiFi
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }

    TraceMsg(net.connected() ? "Avant: connected" : "Avant: NOT connected");
    clientHA.begin(MQTTServer, net);
    // clientHA2.setServer(MQTTServer, 1883);
    mqttConnect();
    TraceMsg(net.connected() ? "Apres: connected" : "Apres: NOT connected");
    clientHA.onMessage(messageReceivedHA);
    // clientHA2.setCallback(callback);
    clientHA.loop();
    delay(10); // <- fixes some issues with WiFi stability
    if (clientHA.connected())
        TraceMsg("ClientHA connected");
    else
        TraceMsg("ClientHA NOT connected");
}

void mqttConnect()
{
    TraceMsg("connecting to HA...");

    // Create a random client ID
    String clientId = "NewtClient-";
    clientId += String(random(0xffff), HEX);
    while (!clientHA.connect(clientId.c_str(), MQTTUser, MQTTPassword))
    {
        Serial.print(".");
        delay(5000);
    }
    clientHA.subscribe(MQTTTopic);
    TraceMsg("Connected HA!");
}

void callback(char *topic, byte *payload, unsigned int length)
{
    TraceMsg("callback");
    TraceMsg(topic);

    char *msg = (char *)payload;
}

void messageReceivedHA(String &topic, String &payload)
{
    // TraceMsg(topic.c_str());
    // TraceMsg(payload.c_str());

    if (payload.length() < 1)
        return;

    if (topic.indexOf("HAStatus") > 0)
    {
        Serial.println("We got the message HA");
        DynamicJsonDocument jsonDoc(1024);
        deserializeJson(jsonDoc, payload);

        if (jsonDoc.containsKey("Msg"))
        {
            // ToDo: store and display msg
            return;
        }

        const char *s = jsonDoc["Date"];
        HADate = s;
        TInt = jsonDoc["TInt"];
        TExt = jsonDoc["TExt"];
        HInt = jsonDoc["HInt"];
        HExt = jsonDoc["HExt"];
        PExt = jsonDoc["PExt"];
        VA = jsonDoc["VA"];
        NbL = jsonDoc["NbL"];
        NbF = jsonDoc["NbF"];
        NbV = jsonDoc["NbV"];
        NbvF = jsonDoc["NbvF"];
        NbvV = jsonDoc["NbvV"];
        CO2 = jsonDoc["CO2"];
        QAir = jsonDoc["QAir"];
        TETN = jsonDoc["TETN"];
        TETS = jsonDoc["TETS"];
        TEB = jsonDoc["TEB"];
        TCS = jsonDoc["TCS"];
        // TMH = jsonDoc["TMH"];
        // TMB = jsonDoc["TMB"];

        DisplayInfo();
    }
}

void DispR(int x, int y, const char *s, int oneOffset = 7)
{
    display.getTextBounds(s, 0, 0, &xP, &yP, &w, &h);
    int offX = 0;
    if (s[strlen(s) - 1] == '1')
        offX = oneOffset;
    display.setCursor(x - w - offX, y);
    display.print(s);
}

void DispL(int x, int y, const char *s)
{
    display.setCursor(x, y);
    display.print(s);
}

void DispIR(int x, int y, int v, int oneOffset = 7)
{
    char buffer[6];
    sprintf(buffer, "%d", v);
    DispR(x, y, buffer, oneOffset);
}

// Redisplay screen, entry point
// Regardless of displayMode, always display long date on top of screen
void DisplayInfo()
{
    char daysOfTheWeek[7][12] = {"Dimanche", "Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi"};
    char monthsOfTheYear[12][12] = {"Janvier", "Fevrier", "Mars", "Avril", "Mai", "Juin", "Juillet", "Aout", "Septembre", "Octobre", "Novembre", "Decembre"};

    // Decode date to calculate week day
    struct tm t;
    sscanf(HADate.c_str(), "%d-%d-%dT%d:%d:%d", &t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min, &t.tm_sec);
    t.tm_year -= 1900; // compensate expected ranges
    t.tm_mon -= 1;
    t.tm_wday = t.tm_yday = t.tm_isdst = 0;
    time_t localTime = mktime(&t);
    t = *localtime(&localTime);

    char dateChar[80];
    sprintf(dateChar, "%s %u %s, %2d:%02d:%02d", daysOfTheWeek[t.tm_wday], t.tm_mday, monthsOfTheYear[t.tm_mon], t.tm_hour, t.tm_min, t.tm_sec);

    display.fillScreen(BGCOLOR);
    display.setTextColor(TEXTCOLOR);

    display.setFont(&FreeSansBold12pt7b);
    int dateH = 0;
    int displayMarginWTemp = displayMarginW * 1;

    display.getTextBounds(dateChar, 0, 0, &xP, &yP, &w, &h);
    int dateY = 0 + displayMarginH / 2 + h;
    int dateX = displayWidth - (w + displayMarginWTemp);
    dateH = h;

    display.setCursor(dateX, dateY);
    display.println(dateChar);

    switch (displayMode)
    {
    default:
        DisplayMode0();
        break;
    case 1:
        DisplayMode1();
        break;
    case 2:
        DisplayMode2();
        break;
    }

    display.refresh();
}

void DisplayMode0()
{
    display.setFont(&FreeSansBold12pt7b);
    DispR(35, 79, "In");
    DispR(35, 128, "Ex");

    display.setFont(&FreeSans12pt7b);
    DispL(145, 79, "C");
    DispL(226, 79, "%");
    DispL(145, 128, "C");
    DispL(226, 128, "%");
    DispL(350, 128, "hPa");

    display.setFont(&FreeSans9pt7b);
    DispL(350, 79, "ppm");
    DispL(350, 63, "C02");

    char TIntStr[7], TExtStr[7];
    sprintf(TIntStr, "%5.1lf", TInt);
    sprintf(TExtStr, "%5.1lf", TExt);

    display.setFont(&FreeSansBold24pt7b);
    DispR(141, 79, TIntStr);
    DispIR(221, 79, HInt);
    DispIR(343, 79, CO2);

    DispR(141, 128, TExtStr);
    DispIR(221, 128, HExt);
    DispIR(343, 128, PExt);

    display.setFont(&FreeSans9pt7b);
    DispR(60, 190, "P.Fen");
    DispR(60, 228, "Velux");
    DispL(45, 153, "Fenetres");
    DispL(125, 153, "Volets");

    display.setFont(&FreeSansBold24pt7b);
    DispIR(95, 190, NbF, 10);
    DispIR(155, 190, NbV, 10);
    DispIR(95, 230, NbvF, 10);
    DispIR(155, 230, NbvV, 10);

    display.setFont(&FreeSans9pt7b);
    DispR(207, 190, "Lumi");
    DispR(207, 228, "QAir");
    DispL(375, 229, "VA");

    display.setFont(&FreeSansBold24pt7b);
    DispIR(260, 190, NbL);
    DispIR(260, 230, QAir);
    DispIR(370, 230, VA);
}

void DisplayMode1()
{
    display.setFont(&FreeSansBold12pt7b);
    DispR(28, 116, "In");
    DispR(35, 221, "Ex");

    display.setFont(&FreeSans12pt7b);
    DispL(235, 116, "C");
    DispL(375, 116, "%");
    DispL(235, 221, "C");
    DispL(375, 221, "%");

    char TIntStr[7], TExtStr[7];
    sprintf(TIntStr, "%5.1lf", TInt);
    sprintf(TExtStr, "%5.1lf", TExt);

    display.setFont(&FreeSansBold50pt7b);
    DispR(230, 116, TIntStr, 13);
    DispIR(370, 116, HInt, 13);

    DispR(230, 221, TExtStr, 13);
    DispIR(370, 221, HExt, 13);
}

void DisplayMode2()
{
    display.setFont(&FreeSansBold12pt7b);
    // DispL(39, 65, "Temperatures Exterieures");
    DispL(5, 80, "Terr N");
    DispL(5, 129, "Terr S");
    DispL(5, 178, "Balcon");
    DispL(5, 230, "M.Ext");

    DispL(222, 80, "C/S");
    // DispL(225, 129, "M.H");
    // DispL(225, 178, "M.B");
    DispL(222, 230, "M.Int");

    display.setFont(&FreeSans12pt7b);
    DispL(185, 80, "C");
    DispL(185, 129, "C");
    DispL(185, 178, "C");
    DispL(185, 230, "C");

    DispL(375, 80, "C");
    // DispL(375, 129, "C");
    // DispL(375, 178, "C");
    DispL(375, 230, "C");

    char TETNStr[7], TETSStr[7], TEBStr[7];
    sprintf(TETNStr, "%5.1lf", TETN);
    sprintf(TETSStr, "%5.1lf", TETS);
    sprintf(TEBStr, "%5.1lf", TEB);
    char TExtStr[7], TIntStr[7];
    sprintf(TExtStr, "%5.1lf", TExt);
    sprintf(TIntStr, "%5.1lf", TInt);
    char TCSStr[7];
    sprintf(TCSStr, "%5.1lf", TCS);
    // char TMHStr[7], TMBStr[7];
    // sprintf(TMHStr, "%5.1lf", TMH);
    // sprintf(TMBStr, "%5.1lf", TMB);

    display.setFont(&FreeSansBold24pt7b);
    DispR(178, 80, TETNStr);
    DispR(178, 129, TETSStr);
    DispR(178, 178, TEBStr);
    DispR(178, 230, TExtStr);

    DispR(370, 80, TCSStr);
    // DispR(370, 129, TMHStr);
    // DispR(370, 178, TMBStr);
    DispR(370, 230, TIntStr);
}

void beep()
{
    digitalWrite(SPKR_CTRL, HIGH);
    ledcWriteTone(BUZZER_CHANNEL, BEEP_FREQUENCY);
}

void beepOff()
{
    ledcWriteTone(BUZZER_CHANNEL, 0);
    digitalWrite(SPKR_CTRL, LOW);
}

int pressCount = 0;
int yTab = 25;
int xTab = 10;

void loop()
{
    if (padPressed)
    {

        if (pressCount > 6)
        {
            pressCount = 0;
            display.fillScreen(BGCOLOR);
            display.setTextColor(TEXTCOLOR);
            int startX = displayMarginW / 2;
            int startY = displayMarginH * 2 + 10;

            display.setCursor(startX, startY);
            display.setFont(&FreeSansBold12pt7b);
            display.print("TOUCH ANY PAD");
        }

        display.setCursor(xTab, 60 + yTab * pressCount);
        display.setFont(&FreeSans12pt7b);
        display.print("Pressed: ");
        Serial.print("Pressed-Serial: ");

        switch (selectedTouchpad)
        {
        case PAD_ONE:
            // display.print("PAD_ONE");
            // Serial.print("PAD_ONE");
            displayMode = 0;
            DisplayInfo();
            break;
        case PAD_TWO:
            // display.print("PAD_TWO");
            // Serial.print("PAD_TWO");
            displayMode = 1;
            DisplayInfo();
            break;
        case PAD_THREE:
            // display.print("PAD_THREE");
            // Serial.print("PAD_THREE");
            displayMode = 2;
            DisplayInfo();
            break;
        case PAD_FOUR:
            // display.print("PAD_FOUR");
            // Serial.print("PAD_FOUR");
            displayMode = 3;
            DisplayInfo();
            break;
        case BUTTON_A:
            display.print("BUTTON_A");
            Serial.print("BUTTON_A");
            break;
        case BUTTON_B:
            display.print("BUTTON_B");
            Serial.print("BUTTON_B");
            break;
        case BUTTON_C:
            display.print("BUTTON_C");
            Serial.print("BUTTON_C");
            break;
        case BUTTON_D:
            display.print("BUTTON_D");
            Serial.print("BUTTON_D");
            break;
        case BUTTON_E:
            display.print("BUTTON_E");
            Serial.print("BUTTON_E");
            break;
        case BUTTON_F:
            display.print("BUTTON_F");
            Serial.print("BUTTON_F");
            break;
        default:
            // statements
            break;
        }
        pressCount++;
        padPressed = false;
        display.refresh();
        beep();
        delay(50);
        beepOff();
    }

    delay(50);

    if (WiFi.status() != WL_CONNECTED)
    {
        display.fillScreen(BGCOLOR);
        display.setTextColor(TEXTCOLOR);
        int startX = displayMarginW / 2;
        int startY = displayMarginH * 2 + 10;

        display.setCursor(startX, startY);
        display.setFont(&FreeSansBold12pt7b);
        display.print("WIFI DISCONNECTED");

        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
        delay(5000);
        ConnectWiFi();
    }

    clientHA.loop();
}
