#include <BluetoothSerial.h>
BluetoothSerial bt;
void setup() {
  // put your setup code here, to run once:
  bt.begin("DAC");
  Serial.begin(9600);

}

void loop() {
  // put your main code here, to run repeatedly:
  if(bt.available()){
    char cmd = bt.read();
    Serial.print(cmd);
    bt.write('b');
  }else{
    Serial.println("no bluetooth available");
  }
     delay(1000);
}
