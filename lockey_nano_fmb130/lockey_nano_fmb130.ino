#define TRIG 11
#define ECHO 12
#define Close 4
#define limitin 3
#define limitout 5
#define ultraOut 6
#define GPSin 2 //GPS trigger delay to arduino 


int pos;
int car_distance;
int Check = 0;
int car;
uint32_t prevTime;
bool interruptFlag = 0;

int distance() {
  digitalWrite(TRIG, LOW); // Set the trigger pin to low for 2uS
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); // Send a 10uS high to trigger ranging
  delayMicroseconds(20);
  digitalWrite(TRIG, LOW); // Send pin low again
  car_distance = pulseIn(ECHO, HIGH, 26000); // Read in times pulse
  car_distance = car_distance / 58; //C
  Serial.print("ultra distance: ");
  Serial.println(car_distance);
  if (car_distance > 100 || car_distance == 0) {
    digitalWrite(ultraOut, HIGH);
    Serial.println( "car = 1");
    //    car = 1;
    return 1; //ga ada mobil
  }
  if (car_distance < 100 && car_distance > 0)
  {
    digitalWrite(ultraOut, LOW);
    Serial.println( "car = 0");
    //    car = 0;
    return 0; //ada mobil

  }
}


void closing() {
  Serial.println("Lockey closing");
  digitalWrite(Close, LOW);
  delay(100);
  digitalWrite(Close, HIGH);
}

//void opening() {
//  Serial.println("Lockey Open");
//  digitalWrite(Open, HIGH);
//  delay(20);
//  digitalWrite(Open, LOW);
//}

void delay5minutes() {
  Serial.println("interrrupt detected");
  Serial.println("process stopped");
  distance();
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  //  pinMode(Open, OUTPUT);
  pinMode(Close, OUTPUT);
  pinMode(limitin, INPUT_PULLUP);
  pinMode(limitout, OUTPUT);
  pinMode(ultraOut, OUTPUT);
  pinMode(GPSin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(GPSin), delay5minutes, LOW);
  Serial.println("restarted");
  digitalWrite(Close,HIGH);
  }

void loop() {
  if (millis() - prevTime > 10000)
  {
    pos = digitalRead(limitin);
    Serial.print("limit: ");
    Serial.println(pos);
    if ( pos == 0) {
      digitalWrite(limitout, HIGH);
      Serial.println("lockey is closed");
      delay(30000);
      prevTime = millis();
      return;
    }
    else {
      digitalWrite(limitout, LOW);
      car = distance();
      prevTime = millis();
      if (car == 0) {
        Serial.println("car detected, delay 5sec");
//        delay(5000);
      }
      if (car == 1) {   
        Serial.println("no car detected");
        delay(10000);
        closing();
//        delay(5000);
      }
    }
    delay(10000);
  }

  //  SerialCommand();
}
