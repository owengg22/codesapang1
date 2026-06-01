#include <WiFi.h>
#include <WiFiUdp.h>
#include <FastLED.h>

//==================================================
// WIFI
//==================================================

const char* ssid     = "SUMSANG";
const char* password = "12345678";

WiFiUDP udp;
const int UDP_PORT = 4210;

//==================================================
// LED
//==================================================

#define DATA_PIN 27
#define NUM_LEDS 10

CRGB leds[NUM_LEDS];

//==================================================
// MODE
//==================================================

enum Mode
{
  MODE_NORMAL,
  MODE_FRONT,
  MODE_REAR,
  MODE_BOTH,
  MODE_LEFT,
  MODE_RIGHT,
  MODE_HAZARD
};

Mode currentMode = MODE_NORMAL;

//==================================================
// TIMER
//==================================================

unsigned long previousMillis = 0;

int turnStep = 0;
bool turnPause = false;

const uint16_t turnStepTime  = 100;
const uint16_t turnPauseTime = 300;

bool hazardState = false;
unsigned long hazardMillis = 0;

//==================================================
// SETUP
//==================================================

void setup()
{
  Serial.begin(115200);

  delay(2000);

  Serial.println();
  Serial.println("================================");
  Serial.println(" ESP32 RECEIVER START");
  Serial.println("================================");

  // LED

  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.clear();
  FastLED.show();

  // WIFI

  Serial.print("Connecting to WiFi : ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println();
  Serial.println("WIFI CONNECTED !");
  Serial.print("SSID      : ");
  Serial.println(WiFi.SSID());

  Serial.print("IP ADDRESS: ");
  Serial.println(WiFi.localIP());

  Serial.print("RSSI      : ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");

  udp.begin(UDP_PORT);

  Serial.println();
  Serial.print("UDP PORT  : ");
  Serial.println(UDP_PORT);

  Serial.println("Receiver Ready");
  Serial.println("================================");
}

//==================================================
// LOOP
//==================================================

void loop()
{
  receiveCommand();

  switch(currentMode)
  {
    case MODE_NORMAL:
      drawNormal(false,false);
      break;

    case MODE_FRONT:
      drawNormal(true,false);
      break;

    case MODE_REAR:
      drawNormal(false,true);
      break;

    case MODE_BOTH:
      drawNormal(true,true);
      break;

    case MODE_LEFT:
      runLeftSignal();
      break;

    case MODE_RIGHT:
      runRightSignal();
      break;

    case MODE_HAZARD:
      runHazard();
      break;
  }
}

//==================================================
// RECEIVE UDP
//==================================================

void receiveCommand()
{
  int packetSize = udp.parsePacket();

  if(packetSize)
  {
    char incoming[50];

    int len = udp.read(incoming, sizeof(incoming)-1);

    if(len > 0)
      incoming[len] = '\0';

    String cmd = String(incoming);

    Serial.print("COMMAND RECEIVED : ");
    Serial.println(cmd);

    turnStep = 0;
    turnPause = false;

    if(cmd == "NORMAL")
      currentMode = MODE_NORMAL;

    else if(cmd == "FRONT_ON")
      currentMode = MODE_FRONT;

    else if(cmd == "REAR_ON")
      currentMode = MODE_REAR;

    else if(cmd == "BOTH_ON")
      currentMode = MODE_BOTH;

    else if(cmd == "LEFT")
      currentMode = MODE_LEFT;

    else if(cmd == "RIGHT")
      currentMode = MODE_RIGHT;

    else if(cmd == "HAZARD")
      currentMode = MODE_HAZARD;
  }
}

//==================================================
// MODE NORMAL
//==================================================

void drawNormal(bool frontBright, bool rearBright)
{
  static unsigned long refresh = 0;

  if(millis() - refresh < 50)
    return;

  refresh = millis();

  for(int i=0;i<5;i++)
  {
    leds[i] = frontBright ?
              CRGB(255,255,255) :
              CRGB(5,5,5);
  }

  for(int i=5;i<10;i++)
  {
    leds[i] = rearBright ?
              CRGB(255,0,0) :
              CRGB(5,0,0);
  }

  FastLED.show();
}

//==================================================
// HAZARD
//==================================================

void runHazard()
{
  if(millis() - hazardMillis >= 500)
  {
    hazardMillis = millis();
    hazardState = !hazardState;
  }

  FastLED.clear();

  leds[4] = CRGB(5,5,5);
  leds[5] = CRGB(5,0,0);

  if(hazardState)
  {
    for(int i=0;i<=3;i++)
      leds[i] = CRGB(255,180,0);

    for(int i=6;i<=9;i++)
      leds[i] = CRGB(255,180,0);
  }

  FastLED.show();
}

//==================================================
// SEIN KANAN
//==================================================

void runRightSignal()
{
  unsigned long now = millis();

  if(turnPause)
  {
    if(now - previousMillis >= turnPauseTime)
    {
      turnPause = false;
      turnStep = 0;
    }
    return;
  }

  if(now - previousMillis >= turnStepTime)
  {
    previousMillis = now;

    FastLED.clear();

    for(int i=0;i<=turnStep;i++)
    {
      leds[i] = CRGB(255,180,0);
    }

    FastLED.show();

    turnStep++;

    if(turnStep >= NUM_LEDS)
    {
      FastLED.clear();
      FastLED.show();

      turnPause = true;
      previousMillis = now;
    }
  }
}

//==================================================
// SEIN KIRI
//==================================================

void runLeftSignal()
{
  unsigned long now = millis();

  if(turnPause)
  {
    if(now - previousMillis >= turnPauseTime)
    {
      turnPause = false;
      turnStep = 0;
    }
    return;
  }

  if(now - previousMillis >= turnStepTime)
  {
    previousMillis = now;

    FastLED.clear();

    for(int i=0;i<=turnStep;i++)
    {
      leds[(NUM_LEDS-1)-i] = CRGB(255,180,0);
    }

    FastLED.show();

    turnStep++;

    if(turnStep >= NUM_LEDS)
    {
      FastLED.clear();
      FastLED.show();

      turnPause = true;
      previousMillis = now;
    }
  }
}