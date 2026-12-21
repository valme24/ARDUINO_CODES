#include "Arduino.h"
#include <SoftwareSerial.h>
SoftwareSerial mySerial(16,17);



char cmd[58];
void setup()
{
  pinMode(4, INPUT_PULLUP);
  Serial.begin(19200);
  mySerial.begin(19200);
  memset(cmd, '\0', sizeof(cmd) );
}
int i = 0;
int comp = 0;

void loop()
{
  int aux = digitalRead(4);
  
  while(Serial.available()>0)
  {
    char y = Serial.read();
//    mySerial.print(y);
    cmd[i++] = y;
    if(y==10)
    {
      comp = 1;
    }
  }
  if(aux == 1 && comp == 1)
  {
    mySerial.print(cmd);
    delay(10);
    mySerial.print(cmd);
    delay(10);
    mySerial.print(cmd);
    delay(10);
    mySerial.print(cmd);
    delay(10);
    mySerial.print(cmd);
//    delay(10);
//    mySerial.print(cmd);
//    delay(10);
//    mySerial.print(cmd);
//    mySerial.print(cmd);
//    mySerial.print(cmd);
//    mySerial.print(cmd);
//    mySerial.print(cmd);
    Serial.print(cmd);
    memset(cmd, '\0', sizeof(cmd) );
    i = 0;
    comp = 0;
  }
  while(mySerial.available()>0)
  {
    Serial.print((char)mySerial.read());
  }
//  mySerial.println("m3,1,0,");


}