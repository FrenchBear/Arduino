// Home_1602_LCD
// LCD 1602 I2C
//
// 2022-09-06 PV
// 2022-09-07 PV  Version appart
// 2022-09-09 PV  Version avec tags pour LCD 2004
// 2022-09-11 PV  Reprise de la version 2004 pour faire une 1602, juste les messages DT pour l'instant

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const char* ssid = "NUAGEN6_2";
const char* password = "glockenspiel";

// For pijeez
//const char* MQTTServer = "pijeez";
//const char* MQTTUser = "flytox";
//const char* MQTTPassword = "M0squ1tt0!K1ll3r$";

const char* MQTTServer = "teraz";
const char* MQTTUser = ""; // no authentification for teraz
const char* MQTTPassword = "";

const char* MQTTTopic = "PVHome/2004LCD";

WiFiClient espClient;
PubSubClient client(espClient);
long lastMsg = 0;
char msg[50];
int value = 0;


// Low level display support, just 2 lines of 16 chars
// For code simplicity, keep 2004 declarations
char Disp[4][21];

void lcd_refresh()
{
  char szLine[17];
  lcd.setCursor(0, 0);
  sprintf(szLine, "%-16.16s", Disp[0]);
  lcd.print(szLine);
  lcd.setCursor(0, 1);
  sprintf(szLine, "%-16.16s", Disp[3]);
  lcd.print(szLine);
}

// High level display, fields
double Tin = -100;
int Hin = -100;
int Win = -100;
double Tex = -100;
int Hex = -100;
int Pex = -100;

void setup_wifi() {
  sprintf(Disp[0], "Wifi %s", ssid);
  strcpy(Disp[3], "Connecting...");
  lcd_refresh();

  delay(100);
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) 
  {
    delay(500);
    Serial.print(".");
  }
  randomSeed(micros());
  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());

  sprintf(Disp[0], "IP:%s", WiFi.localIP().toString().c_str());
  Disp[1][0] = 0;
  lcd_refresh();
}

void format_L1()
{
  strcpy(Disp[1], "In");

  if (Tin>-100)
    sprintf(Disp[1]+strlen(Disp[1]), "%5.1lfC ", Tin);
  else
    strcat(Disp[1], "      ");

  if (Hin>-100)
    sprintf(Disp[1]+strlen(Disp[1]), "%2d%% ", Hin);
  else
    strcat(Disp[1], "    ");

  if (Win>-100)
    sprintf(Disp[1]+strlen(Disp[1]), "%4dW", Win);
  else
    strcat(Disp[1], "     ");
}

void format_L2()
{
  strcpy(Disp[2], "Ex");

  if (Tex>-100)
    sprintf(Disp[2]+strlen(Disp[2]), "%5.1lfC ", Tex);
  else
    strcat(Disp[2], "      ");

  if (Hex>-100)
    sprintf(Disp[2]+strlen(Disp[2]), "%2d%% ", Hex);
  else
    strcat(Disp[2], "    ");

  if (Pex>-100)
    sprintf(Disp[2]+strlen(Disp[2]), "%4dhPa", Pex);
  else
    strcat(Disp[2], "       ");
}

void process_message(const char *s)
{
  int n,f,l,p;
  n = sscanf(s, "Fen:%d Lum:%d Pri:%d", &f, &l, &p);
  if (n==3)
    sprintf(Disp[3], "Fe:%d Lu:%d Pr:%d", f, l, p);
  else  
    strncpy(Disp[3], s, 20);
  Disp[3][20] = 0;
}

void process_chunk(const char *s)
{
  Serial.print(s);
  Serial.println();
  
  char *p = strchr(s, ':');
  if (p==NULL || p-s>2)  // Without prefix or more than 2 chars, assume it's a message shown on last line
  {
    process_message(s);
    return;  
  }

  char prefix[3];
  strncpy(prefix, s, p-s);
  prefix[p-s] = 0;
  if (strcmp(prefix, "DT")==0)
  {
    int wd,d,m,y,h,mi;
    sscanf(p+1, "\"%d %d %d %d %d %d\"", &wd, &d, &m, &y, &h, &mi);
    const char *wdf = "?";
    switch(wd)
    {
      case 1: wdf = "Lu"; break;
      case 2: wdf = "Ma"; break;
      case 3: wdf = "Me"; break;
      case 4: wdf = "Je"; break;
      case 5: wdf = "Ve"; break;
      case 6: wdf = "Sa"; break;
      case 7: wdf = "Di"; break;
    }
    sprintf(Disp[0], "%s%2d/%02d/%d %2d:%02d", wdf, d, m, y, h, mi);
    return;
  }
  else if (strcmp(prefix, "TI")==0)
  {
    sscanf(p+1, "%lf", &Tin);
    format_L1();
    return;
  }
  else if (strcmp(prefix, "HI")==0)
  {
    sscanf(p+1, "%d", &Hin);
    format_L1();
    return;
  }
  else if (strcmp(prefix, "W")==0)
  {
    sscanf(p+1, "%d", &Win);
    format_L1();
    return;
  }
  else if (strcmp(prefix, "TE")==0)
  {
    sscanf(p+1, "%lf", &Tex);
    format_L2();
    return;
  }
  else if (strcmp(prefix, "HE")==0)
  {
    sscanf(p+1, "%d", &Hex);
    format_L2();
    return;
  }
  else if (strcmp(prefix, "PE")==0)
  {
    sscanf(p+1, "%d", &Pex);
    format_L2();
    return;
  }
  else if (strcmp(prefix, "M")==0)
  {
    process_message(p+1);
    return;
  }
  
  // Unknown prefix, show it as a message
  process_message(s);
}

void callback(char* topic, byte* payload, unsigned int length) 
{
  Serial.print("Command from MQTT broker is: ");
  Serial.print(topic);
  Serial.println();

  char buffer[64];
  int lastp = 0;
  int p = 0;
  while (p<length)
  {
    char c = (char)payload[p];
    if (c=='|' || c=='\r' || c=='\n')
    {
      if (p!=lastp)
      {
        strncpy(buffer, (char *)(payload+lastp), p-lastp);
        buffer[p-lastp] = 0;
        process_chunk(buffer);
      }
      lastp = p+1; 
    }
    p++;
  }
  if (p!=lastp)
  {
    strncpy(buffer, (char *)(payload+lastp), p-lastp);
    buffer[p-lastp] = 0;
    process_chunk(buffer);
  }
  lcd_refresh();
  Serial.println();
} //end callback

void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) 
  {
    Serial.print("Attempting MQTT connection...");
    // Create a random client ID
    String clientId = "ESP8266Client-";
    clientId += String(random(0xffff), HEX);
    // Attempt to connect
    //if (client.connect(clientId.c_str(), MQTTUser, MQTTPassword))
    if (client.connect(clientId.c_str()))
    {
      Serial.println("connected");
     //once connected to MQTT broker, subscribe command if any
      client.subscribe(MQTTTopic);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 6 seconds before retrying
      delay(6000);
    }
  }
} //end reconnect()

void setup() {
  Serial.begin(115200);

  lcd.init();   // initializing the LCD
  lcd.backlight(); // Enable or Turn On the backlight
  lcd.clear();
  Disp[0][0] = Disp[0][1] = Disp[0][2] = Disp[0][3] = 0;

  setup_wifi();

  strcpy(Disp[3], "MQTT connection...");
  lcd_refresh();
  client.setServer(MQTTServer, 1883);
  strcpy(Disp[3], MQTTTopic);
  lcd_refresh();

  delay(3000);
  Disp[0][0] = Disp[1][0] = Disp[2][0] = Disp[3][0] = 0;
  lcd_refresh();
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.setCallback(callback);
  client.loop();
}
