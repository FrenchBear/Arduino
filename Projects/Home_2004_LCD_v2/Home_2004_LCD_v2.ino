// Home_2004_LCD_v2
// Show Home Assistant status on LCD 2004 using I2C
// Protocol v2 using JSon payload
//
// 2022-09-06 PV
// 2022-09-07 PV  Version appart
// 2022-09-09 PV  Version avec tags pour LCD 2004
// 2022-09-09 PV  Utilise le broker MQTT sur teraz
// 2022-12-19 PV  Serveur on2ha
// 2023-01-19 PV  Protocol v2 using JSon payload
// 2023-01-20 PV  Handle Msg payload correctly
// 2023-02-05 PV  Fixed typos and Tint in msg instead of TInt (it's case significant)

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>

LiquidCrystal_I2C lcd(0x27, 20, 4);
DynamicJsonDocument jsonDoc(1024);

const char* ssid = "NUAGEN6_2";
const char* password = "glockenspiel";

// For on2ha
const char* MQTTServer = "192.168.1.25";
const char* MQTTUser = "flytox";
const char* MQTTPassword = "M0squ1tt0!K1ll3r$";
const char* MQTTTopic = "PVHome/HAStatus";

WiFiClient espClient;
PubSubClient client(espClient);
long lastMsg = 0;
char msg[50];
int value = 0;

// Low level display support, just 4 lines of 20 chars
char Disp[4][21];

// Show date in French
static const char *Jours[] = { "Dim", "Lun", "Mar", "Mer", "Jeu", "Ven", "Sam" };
static const char *Mois[] = { "Jan", "Fev", "Mar", "Avr", "Mai", "Jun", "Jul", "Aou", "Sep", "Oct", "Nov", "Dec" };

void lcd_refresh()
{
  for (int i=0 ; i<4 ; i++)
  {
    lcd.setCursor(0, i);
    char szLine[21];
    sprintf(szLine, "%-20.20s", Disp[i]);
    lcd.print(szLine);
  }
}

void setup_wifi() {
  sprintf(Disp[0], "Wifi %s", ssid);
  strcpy(Disp[1], "Connecting...");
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

void callback(char* topic, byte* payload, unsigned int length) 
{
  char *msg = (char *)payload;

  Serial.printf("Command from MQTT broker is: %s\n", topic);
  Serial.println(msg);
  Serial.println();

  DeserializationError error = deserializeJson(jsonDoc, msg);
  if (error)
  {
    Serial.printf("Deserialization error: %s\n", error.c_str());
    return;
  }

  // Check first if it's a Msg payload, in case we just process it
  if (jsonDoc.containsKey("Msg"))
  {
    String Msg = jsonDoc["Msg"];
    Serial.printf("Msg: %s\n", Msg.c_str());

    strncpy(Disp[3], Msg.c_str(), 20);
    Disp[3][20] = 0;
    lcd_refresh();
    return;
  }

  Serial.printf("Decode fields\n");
  String Date = jsonDoc["Date"];
  double TInt = jsonDoc["TInt"];
  double TExt = jsonDoc["TExt"];
  int HInt = jsonDoc["HInt"];
  int HExt = jsonDoc["HExt"];
  int PExt = jsonDoc["PExt"];
  int VA = jsonDoc["VA"];
  int NbL = jsonDoc["NbL"];
  int NbF = jsonDoc["NbF"];
  int NbV = jsonDoc["NbV"];
  int NbvF = jsonDoc["NbvF"];
  int NbvV = jsonDoc["NbvV"];
  int CO2 = jsonDoc["CO2"];
  int QAir = jsonDoc["QAir"];

  Serial.printf("Decode date\n");
  // Decode date to calculate week day
  struct tm t;
  sscanf(Date.c_str(), "%d-%d-%dT%d:%d:%d", &t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min, &t.tm_sec);
  t.tm_year -= 1900; // compensate expected ranges
  t.tm_mon -= 1;
  t.tm_wday = t.tm_yday = t.tm_isdst = 0;
  time_t localTime = mktime(&t);
  t = *localtime(&localTime);

  Serial.printf("Generate output\n");
  sprintf(Disp[0], "%s %2d %s %d  %2d:%02d", Jours[t.tm_wday], t.tm_mday, Mois[t.tm_mon], t.tm_year%100, t.tm_hour, t.tm_min);
  sprintf(Disp[1], "In%5.1lfC %2d%% %4dVA", TInt, HInt, VA);
  sprintf(Disp[2], "Ex%5.1lfC %2d%% %4dhPa", TExt, HExt, PExt);
  sprintf(Disp[3], "L%d F%d V%d f%d v%d Q%d", NbL, NbF, NbV, NbvF, NbvV, QAir);
  lcd_refresh();
}

void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) 
  {
    Serial.print("Attempting MQTT connection...");
    // Create a random client ID
    String clientId = "ESP8266Client-";
    clientId += String(random(0xffff), HEX);
    // Attempt to connect
    if (client.connect(clientId.c_str(), MQTTUser, MQTTPassword))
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

  strcpy(Disp[1], "MQTT connection...");
  lcd_refresh();
  client.setServer(MQTTServer, 1883);
  sprintf(Disp[1], "MQTT: %s", MQTTServer);
  strcpy(Disp[2], MQTTTopic);
  lcd_refresh();

  //delay(3000);
  Disp[0][0] = Disp[1][0] = 0;
  //lcd_refresh();
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.setCallback(callback);
  client.loop();
}
