// Lesson 14
// 7-segment I2C
//
// 2022-09-06 PV

/*  ___   ___  ___  _   _  ___   ___   ____ ___  ____  
 * / _ \ /___)/ _ \| | | |/ _ \ / _ \ / ___) _ \|    \ 
 *| |_| |___ | |_| | |_| | |_| | |_| ( (__| |_| | | | |
 * \___/(___/ \___/ \__  |\___/ \___(_)____)___/|_|_|_|
 *                  (____/ 
 * Recive the data published by the MQTT client and display it on the 4-digital display
 * Tutorial URL 
 * CopyRight www.osoyoo.com
 */

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <TM1637Display.h>

// Update these with values suitable for your network.
const char* ssid = "NUAGEN6_2";
const char* password = "glockenspiel";
const char* mqtt_server = "pijeez";

const char* MQTTUser = "flytox";
const char* MQTTPassword = "M0squ1tt0!K1ll3r$";

const int CLK = D2; //Set the CLK pin connection to the display
const int DIO = D3; //Set the DIO pin connection to the display

TM1637Display display(CLK, DIO); //set up the 4-Digit Display.
WiFiClient espClient;
PubSubClient client(espClient);
long lastMsg = 0;
char msg[50];
int value = 0;
void setup_wifi() {
   delay(100);
  // We start by connecting to a WiFi network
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
}

void callback(char* topic, byte* payload, unsigned int length) 
{
  Serial.print("Command from MQTT broker is : ");
  Serial.print(topic);
  Serial.println();

  if (length>9) length=9;
  char buffer[10];
  for (int i=0 ; i<length ; i++)
    buffer[i] = (char)payload[i];
  buffer[length]=0;
   /*
  Serial.print(" publish data is:");
  for(int i=0;i<length;i++)
  {
    display.showNumberDec((char)payload[i],false,4,0); //Display the numCounter value;
    Serial.print(payload[i]);
  }
  Serial.println();
  */
  Serial.printf("Payload: %s\n", buffer);
  int num = atoi(buffer);
  display.showNumberDec(num, false, 4, 0);
  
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
    if (client.connect(clientId.c_str(), MQTTUser, MQTTPassword))
    {
      Serial.println("connected");
     //once connected to MQTT broker, subscribe command if any
      client.subscribe("OsoyooCommand");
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
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  display.setBrightness(0x0a); //set the diplay to maximum brightness
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.setCallback(callback);
  client.loop();

}
