// S04a Contrôle une LED (D1) par un bouton (D2) sur le NodeMCU
// 1ère version, bouton pressé=LED allumée, bouton non pressé=LED éteinte
// 2022-08-24 PV


int ledpin = 5; // D1(gpio5)
int button = 4; // D2(gpio4)
int buttonState = 0;

void setup() {
  pinMode(ledpin, OUTPUT);
  pinMode(button, INPUT);
}

void loop() {
  buttonState = digitalRead(button); // put your main code here, to run repeatedly:
  if (buttonState==1)
  {
    digitalWrite(ledpin, HIGH); 
    delay(200);
  }
  if (buttonState==0)
  {
    digitalWrite(ledpin, LOW); 
    delay(200);
  }
}
