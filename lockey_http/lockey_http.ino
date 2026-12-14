#include "secrets.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include "RTClib.h"
#include "time.h"
#include <HTTPClient.h>
#include <EEPROM.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
int boot_trigger = 0;
int tone_flag = 0;
int restart_flag = 0;
int status_lockey;
int command_flag = 0;

WebServer server(80);

int flag_first_data = 0;

String get_direct_addr = SECRET_API_URL "/lockey/getStatus/" DEVICE_ID; 
String post_direct_addr = SECRET_API_URL "/lockey/postStatus/";

String get_gateway_addr = SECRET_API_URL "/lockey/getStatus/" DEVICE_ID;//ganti dengan api dari raspberry
String post_gateway_addr = SECRET_API_URL "/lockey/postStatus/";//ganti dengan api dari raspberry

String restart_validation = SECRET_API_URL "/lockey/postRestart/";

String data_to_concat ="";
String booking_command = "1";
int c_restart = 0;
DynamicJsonDocument doc(1024);

//time local & NTP config
const char* ntpServer = "id.pool.ntp.org";
const long  gmtOffset_sec = 3600*7;
const int   daylightOffset_sec = 3600;
String time_to_pub = "";
int day_now, month_now, year_now, hour_now, min_now, sec_now;

// ir sensor pin
#define lm1 12
#define lm2 13
#define lm3 15
int lm1read, lm2read, lm3read = 0;

//battery voltage buffer
float percen_vbat, percen_buffer_vbat ;
float voltage_vbat = 0;

//usage calculate
unsigned int start_time = 0;
unsigned int end_time = 0;
unsigned int parking_duration = 0;

// motor pin
#define r0 18 
#define r1 19
#define buzzer 17 
#define voltage 34

//ultrasonic pin
#define trigger 14
#define echo 35
int obstacle = 0;
int car_distance = 0;

//deepsleep config
#define uS_TO_S_FACTOR 1000000ULL  /* Conversion factor for micro seconds to seconds */
#define TIME_TO_SLEEP_LONG  36000        /* Time ESP32 will go to sleep (in seconds) */
#define TIME_TO_SLEEP_SHORT  10        /* Time ESP32 will go to sleep (in seconds) */

RTC_DATA_ATTR int bootCount = 0;
RTC_DS1307 rtc;

//wifi setup
const char* host = DEVICE_ID;
const char* ssid = SECRET_WIFI_SSID;
const char* password = SECRET_WIFI_PASSWORD;

//command buffer
int buzzer_flag = 0;
String time_detail = "";
int close_time = 300000;

// unsigned long send_interval  = 1800000;//publish interval real
unsigned long send_interval  = 300000;//publish interval debugging
unsigned long previousTime = 0;//millis buffer
//millis() == milisekon timer dari internal clock arduino

String state = "1"; //string state to send

//production code
String imei = DEVICE_ID;
 String latitude = SECRET_LATITUDE;
 String longitude = SECRET_LONGITUDE;

//addres EEPROM
int status_lockey_addr = 9;


//web OTA
/* Style */
String style =
"<style>#file-input,input{width:100%;height:44px;border-radius:4px;margin:10px auto;font-size:15px}"
"input{background:#f1f1f1;border:0;padding:0 15px}body{background:#3498db;font-family:sans-serif;font-size:14px;color:#777}"
"#file-input{padding:0;border:1px solid #ddd;line-height:44px;text-align:left;display:block;cursor:pointer}"
"#bar,#prgbar{background-color:#f1f1f1;border-radius:10px}#bar{background-color:#3498db;width:0%;height:10px}"
"form{background:#fff;max-width:258px;margin:75px auto;padding:30px;border-radius:5px;text-align:center}"
".btn{background:#3498db;color:#fff;cursor:pointer}</style>";

/* Login page */
String loginIndex = 
"<form name=loginForm>"
"<h1>ESP32 Login</h1>"
"<input name=userid placeholder='User ID'> "
"<input name=pwd placeholder=Password type=Password> "
"<input type=submit onclick=check(this.form) class=btn value=Login></form>"
"<script>"
"function check(form) {"
"if(form.userid.value=='" SECRET_OTA_USER "' && form.pwd.value=='" SECRET_OTA_PASSWORD "')"
"{window.open('/serverIndex')}"
"else"
"{alert('Error Password or Username')}"
"}"
"</script>" + style;
 
/* Server Index Page */
String serverIndex = 
"<script src='https://ajax.googleapis.com/ajax/libs/jquery/3.2.1/jquery.min.js'></script>"
"<form method='POST' action='#' enctype='multipart/form-data' id='upload_form'>"
"<input type='file' name='update' id='file' onchange='sub(this)' style=display:none>"
"<label id='file-input' for='file'>   Choose file...</label>"
"<input type='submit' class=btn value='Update'>"
"<br><br>"
"<div id='prg'></div>"
"<br><div id='prgbar'><div id='bar'></div></div><br></form>"
"<script>"
"function sub(obj){"
"var fileName = obj.value.split('\\\\');"
"document.getElementById('file-input').innerHTML = '   '+ fileName[fileName.length-1];"
"};"
"$('form').submit(function(e){"
"e.preventDefault();"
"var form = $('#upload_form')[0];"
"var data = new FormData(form);"
"$.ajax({"
"url: '/update',"
"type: 'POST',"
"data: data,"
"contentType: false,"
"processData:false,"
"xhr: function() {"
"var xhr = new window.XMLHttpRequest();"
"xhr.upload.addEventListener('progress', function(evt) {"
"if (evt.lengthComputable) {"
"var per = evt.loaded / evt.total;"
"$('#prg').html('progress: ' + Math.round(per*100) + '%');"
"$('#bar').css('width',Math.round(per*100) + '%');"
"}"
"}, false);"
"return xhr;"
"},"
"success:function(d, s) {"
"console.log('success!') "
"},"
"error: function (a, b, c) {"
"}"
"});"
"});"
"</script>" + style;

WiFiClient wifiClient; 

void printLocalTime(){ 
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time");
    return;
  }else{
   hour_now = timeinfo.tm_hour;
   min_now  = timeinfo.tm_min;
   sec_now  = timeinfo.tm_sec;

   day_now = timeinfo.tm_mday;
   month_now = timeinfo.tm_mon + 1;
   year_now = timeinfo.tm_year +1900;
   rtc.adjust(DateTime(year_now, month_now, day_now, hour_now, min_now, sec_now));
  }
}
void setup_wifi() {
    delay(10);
    Serial.println();
    Serial.print("Connecting to ");
    Serial.println(ssid);
    WiFi.begin(ssid, password);

     IPAddress local_IP(192, 168, 0, 112);
     IPAddress gateway(192, 168, 0, 1);
     IPAddress subnet(255, 255, 255, 0);
     IPAddress primaryDNS(8, 8, 8, 8);   //optional
     IPAddress secondaryDNS(8, 8, 4, 4); //optional
   
   if (!WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS)) {
     Serial.println("STA Failed to configure");
   }
  
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
      c_restart += 1;
      if(c_restart >10 ){
        ESP.restart();
      }
    }
    randomSeed(micros());
    Serial.println("");
    Serial.println("IP address: ");
    Serial.println(WiFi.localIP());
}

void setup_wifi_urgent_case() {
    delay(10);
    Serial.println();
    Serial.print("Connecting to ");
    Serial.println(ssid);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    randomSeed(micros());
    Serial.println("");
    Serial.println("IP address: ");
    Serial.println(WiFi.localIP());
}



void wakeup_closing(int flag_tone){
  unsigned int breaking = 5000;
  unsigned int breaktrigger = millis();
  while(1){
  if(flag_tone){
    // Serial.println("buzzering on");
    digitalWrite(buzzer, HIGH);
  }else{
    // Serial.println("buzzering off");
    digitalWrite(buzzer, LOW);
  }
  Serial.print("lm1read: ");
  Serial.print(digitalRead(lm1));
  Serial.print(" || ");
  Serial.print("lm2read: ");
  Serial.println(digitalRead(lm2));
  adjustClose(); // menggerakkan motor ke atas cw
  delay(5); 

  if(millis() - breaktrigger >= breaking ){
    Serial.println("back to opening");
    digitalWrite(buzzer,LOW);
    publish_data("al4");
    Serial.println("lokey tertahan");
    opening();
    state = "0";
    delay(300000);
    ESP.restart();
    break;
    } 

  if(digitalRead(lm1) == 0 && digitalRead(lm2) == 0 ){
     digitalWrite(17, LOW);
     stopMovement();
     tone_flag = 0;
    break;
    }     
   }  
  }


void overclose_closing(int flag_tone){
  obstacle = distance();
    while(1){
    if(flag_tone){
      // Serial.println("buzzering on");
      digitalWrite(buzzer, HIGH);
    }else{
      // Serial.println("buzzering off");
      digitalWrite(buzzer, LOW);
    }
    Serial.print("lm1read: ");
    Serial.print(digitalRead(lm1));
    Serial.print(" || ");
    Serial.print("lm2read: ");
    Serial.println(digitalRead(lm2));
    adjustOpen();
    delay(5); 
    if(digitalRead(lm1) == 0 && digitalRead(lm2) == 0 ){
      digitalWrite(17, LOW);
      stopMovement();
      break;
      }     
    }  
}

void opening(){
  digitalWrite(buzzer,LOW);
  while(1){
  obstacle = distance();
  Serial.print("lm1read: ");
  Serial.print(digitalRead(lm1));
  Serial.print(" || ");
  Serial.print("lm2read: ");
  Serial.println(digitalRead(lm2));
  adjustOpen(); 
  delay(5);
  if(digitalRead(lm1) == 1 && digitalRead(lm2) == 1 ){
    stopMovement();
    break; 
    }     
   }  
  }

  
void publish_data(String stat_send){ //parameter menentukan data yang dikirim
  printLocalTime();
  String str = stat_send + "," + String(percen_vbat) + "," + String(state) + "," + String(car_distance) + "," + String(!obstacle) + "," + time_detail + "," + latitude + "," + longitude + "," + String(parking_duration) + "," + imei ;
  gateway_post(str);
  //1. status send (tipe data ao, pr, al, ac)
  //2. percen battery
  //3. state (keadaan kuping loki) 0 open,, 1 close
  //4. car distance . jarak kendaraan dengan loki
  //5. obstacle ada tidaknya halangan diatas loki
  //6. time detail = time stamp
  //7. latitude
  //8. longitude
  //9. parking duration
  //10. imei
}

void print_wakeup_reason(){
  esp_sleep_wakeup_cause_t wakeup_reason;

  wakeup_reason = esp_sleep_get_wakeup_cause();

  switch(wakeup_reason)
  {
    case ESP_SLEEP_WAKEUP_EXT0 : Serial.println("Wakeup caused by external signal using RTC_IO"); break;
    case ESP_SLEEP_WAKEUP_EXT1 : Serial.println("Wakeup caused by external signal using RTC_CNTL"); break;
    case ESP_SLEEP_WAKEUP_TIMER : Serial.println("Wakeup caused by timer"); break;
    case ESP_SLEEP_WAKEUP_TOUCHPAD : Serial.println("Wakeup caused by touchpad"); break;
    case ESP_SLEEP_WAKEUP_ULP : Serial.println("Wakeup caused by ULP program"); break;
    default : Serial.printf("Wakeup was not caused by deep sleep: %d\n",wakeup_reason); break;
  }
}

int distance(){
    digitalWrite(trigger, LOW); // Set the trigger pin to low for 2uS 
    delayMicroseconds(2); 
    digitalWrite(trigger, HIGH); // Send a 10uS high to trigger ranging 
    delayMicroseconds(20); 
    digitalWrite(trigger, LOW); // Send pin low again 
    car_distance = pulseIn(echo, HIGH,26000); // Read in times pulse    
    car_distance= car_distance/58; //C
    if(car_distance > 120){
        return 0;
    }else if(car_distance > 0 && car_distance <=100){
        return 1;
    }else{
      return 0;
    }
}

void gateway_post(String datapost){
    String post_to = post_gateway_addr + datapost;
    Serial.println(post_to);
   if(WiFi.status()== WL_CONNECTED){
      HTTPClient http;
      http.begin(post_to.c_str());
      http.addHeader("Authorization", "JWT " SECRET_API_TOKEN);
      
      int httpResponseCode = http.GET(); 
      
      if (httpResponseCode>0) {
        Serial.print("HTTP Response code: ");
        Serial.println(httpResponseCode);
        String payload = http.getString();
        Serial.println(payload);
      }
      else {
        Serial.print("Error code: ");
        Serial.println(httpResponseCode);
        direct_post(datapost);
      }
      // Free resources
      http.end();
    }else{
      Serial.println("wifi not connected");
      //setup_wifi();

    }
}

void direct_post(String datapost){
    String post_to = post_direct_addr + datapost;
    Serial.println(post_to);
   if(WiFi.status()== WL_CONNECTED){
      HTTPClient http;
      http.begin(post_to.c_str());
      http.addHeader("Authorization", "JWT " SECRET_API_TOKEN);
      
      int httpResponseCode = http.GET(); 
      
      if (httpResponseCode>0) {
        Serial.print("HTTP Response code: ");
        Serial.println(httpResponseCode);
        String payload = http.getString();
        Serial.println(payload);
      }
      else {
        Serial.print("Error code: ");
        Serial.println(httpResponseCode);
      }
      // Free resources
      http.end();
    }else{
      Serial.println("wifi not connected");
      //setup_wifi();

    }
}

void post_restart(String datapost){
    String post_to = restart_validation + datapost;
    Serial.println(post_to);
   if(WiFi.status()== WL_CONNECTED){
      HTTPClient http;
      http.begin(post_to.c_str());
      http.addHeader("Authorization", "JWT " SECRET_API_TOKEN);
      
      int httpResponseCode = http.GET(); 
      
      if (httpResponseCode>0) {
        Serial.print("HTTP Response code: ");
        Serial.println(httpResponseCode);
        String payload = http.getString();
        Serial.println(payload);
      }
      else {
        Serial.print("Error code: ");
        Serial.println(httpResponseCode);
      }
      // Free resources
      http.end();
    }else{
      Serial.println("wifi not connected");
      //setup_wifi();

    }
}

void get_data_from_gateway(){
   if(WiFi.status()== WL_CONNECTED){
      HTTPClient http;
      http.begin(get_gateway_addr.c_str());
      http.addHeader("Authorization", "JWT " SECRET_API_TOKEN);

      int httpResponseCode = http.GET();
      
      if (httpResponseCode>0) {
        Serial.print("HTTP Response code: ");
        Serial.println(httpResponseCode);
        String payload = http.getString();
        Serial.println("process the data");
        deserializeJson(doc, payload);
        JsonObject obj = doc.as<JsonObject>();
        String command = obj[String("lockey_status")];
        String val_long = obj["lng"];
        String val_lat = obj["lat"];
        int delay_from_user = obj["delay"];
        Serial.print("delay from myveego: ");
        Serial.println(delay_from_user);
        int restart_action = obj["restart"];
        if(restart_action == 1){
          //disini fill step buat ngenormalin restart
          restart_flag = 1;
        }else{
          Serial.println("no command restart");
          restart_flag = 0;
        }

        if(delay_from_user == close_time){
          Serial.println("is same");
        }else{
          //close_time = delay_from_user;
          Serial.println("is different");
        }
        
        booking_command = command;
        Serial.println("command open: ");
        Serial.println(booking_command);
        Serial.print("delay: ");
        Serial.println(close_time);
      }else{
        get_data_from_direct();
      }
      http.end();
    }else{
     boot_trigger +=1;
     if(boot_trigger >= 3){
        ESP.restart();
        }
    }
}

void get_data_from_direct(){
   if(WiFi.status()== WL_CONNECTED){
      HTTPClient http;
      http.begin(get_direct_addr.c_str());
      http.addHeader("Authorization", "JWT " SECRET_API_TOKEN);

      int httpResponseCode = http.GET();
      
      if (httpResponseCode>0) {
        Serial.print("HTTP Response code: ");
        Serial.println(httpResponseCode);
        String payload = http.getString();
        Serial.println("process the data");
        deserializeJson(doc, payload);
        JsonObject obj = doc.as<JsonObject>();
        String command = obj[String("lockey_status")];
        String val_long = obj["lng"];
        String val_lat = obj["lat"];
        int delay_from_user = obj["delay"];
        Serial.print("delay from myveego: ");
        Serial.println(delay_from_user);
        int restart_action = obj["restart"];
        if(restart_action == 1){
          //disini fill step buat ngenormalin restart
          restart_flag = 1;
        }else{
          Serial.println("no command restart");
          restart_flag = 0;
        }

        if(delay_from_user == close_time){
          Serial.println("is same");
        }else{
          //close_time = delay_from_user;
          Serial.println("is different");
        }
        
        booking_command = command;
        Serial.println("command open: ");
        Serial.println(booking_command);
        Serial.print("delay: ");
        Serial.println(close_time);
      }else{
        Serial.println("get direct data is failed !!");
      }
      http.end();
    }else{
     boot_trigger +=1;
     if(boot_trigger >= 3){
        ESP.restart();
        }
    }
}



void adjustClose(){
  digitalWrite(r0, LOW);
  digitalWrite(r1, HIGH);
  }

void adjustOpen(){
  digitalWrite(r0, HIGH);
  digitalWrite(r1, LOW);
  }

void stopMovement(){
  digitalWrite(r0, LOW);
  digitalWrite(r1, LOW);
  }

  void setup() {
  Serial.begin(9600);
  delay(250);
  EEPROM.begin(512);
  status_lockey = EEPROM.read(status_lockey_addr);
  pinMode(lm1, INPUT_PULLUP);
  pinMode(lm2, INPUT_PULLUP);
  pinMode(lm3, INPUT_PULLUP);
  pinMode(r0, OUTPUT);
  pinMode(r1, OUTPUT);
  pinMode(buzzer, OUTPUT);
  pinMode(voltage, INPUT);
  pinMode(trigger, OUTPUT);
  pinMode(echo, INPUT_PULLUP);
  delay(500);
  rtc.begin();
  Serial.setTimeout(500);
  setup_wifi();
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  printLocalTime();
//  rtc.adjust(DateTime(year_now, month_now, day_now, hour_now, min_now, sec_now));
  if (! rtc.isrunning()) {
    Serial.println("RTC is NOT running!");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

 //use mdns for host name resolution/
  if (!MDNS.begin(host)) { //http://esp32.local
    Serial.println("Error setting up MDNS responder!");
    while (1) {
      delay(1000);
    }
  }
  Serial.println("mDNS responder started");
  /*return index page which is stored in serverIndex */
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/html", loginIndex);
  });
  server.on("/serverIndex", HTTP_GET, []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/html", serverIndex);
  });
  /*handling uploading firmware file */
  server.on("/update", HTTP_POST, []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", (Update.hasError()) ? "FAIL" : "OK");
    ESP.restart();
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      Serial.printf("Update: %s\n", upload.filename.c_str());
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { //start with max available size
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      /* flashing firmware to ESP*/
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (Update.end(true)) { //true to set the size to the current progress
        Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
      } else {
        Update.printError(Serial);
      }
    }
  });
  server.begin();

  DateTime time = rtc.now();
  time_detail = String(time.timestamp(DateTime::TIMESTAMP_FULL));
  
  if(digitalRead(lm1) == 1 && digitalRead(lm2) == 1){
    state = "0";
  }else{
    state = "1";
  }
publish_data("al3");
  Serial.println("restart succes");

  //al -> vandal cw
  //al2 -> vandal ccw
  //al3 -> restart
  
 }

void loop(){
Serial.print("lm1= ");
Serial.println(digitalRead(lm1));
Serial.print("lm2= ");
Serial.println(digitalRead(lm2));


delay(5000);

server.handleClient();
obstacle = distance();

DateTime time = rtc.now(); //nanti di masukin di method
time_detail = String(time.timestamp(DateTime::TIMESTAMP_FULL));

 //batttery value filter
  voltage_vbat = (3.3 * ((float)analogRead(34) / 4095));
  percen_vbat = (voltage_vbat/2.10) * 100 ;

   if(percen_buffer_vbat <= 0 ){
     percen_buffer_vbat = percen_vbat;
   }else if(percen_buffer_vbat > 0 && percen_vbat > percen_buffer_vbat){
     percen_vbat = percen_buffer_vbat;
   }else{
     percen_buffer_vbat = percen_vbat;
   }

if(!obstacle){
  Serial.println("no car detected");
    if(digitalRead(lm1) == 1 && digitalRead(lm2) == 1){
        wakeup_closing(1);
        booking_command = "1";
        EEPROM.write(status_lockey_addr, 1); 
        state = "1";
        command_flag = 0;
        publish_data("ac");
        delay(100);
        Serial.println("close done");
    }else if(digitalRead(lm1) == 0 && digitalRead(lm2) == 0){
        Serial.println("normal condition");
        digitalWrite(buzzer, LOW);
    }else if(digitalRead(lm1) == 1 && digitalRead(lm2) == 0){
        overclose_closing(1);
        state = "1";
        command_flag = 0;
        publish_data("al");
        delay(100);
        Serial.println("vandal close ccw done");
    }else{
        wakeup_closing(1);
        command_flag = 0;
        state = "1";
        publish_data("al");
        delay(100);
        Serial.println("vandal close cw done");
    }

}else{
  Serial.println("car detected");
  if (digitalRead(lm1) ==  1 && digitalRead(lm2) == 0){
    digitalWrite(buzzer, HIGH);
    Serial.println("buzzering on because vandal");
  }else if(digitalRead(lm1) ==  0 && digitalRead(lm2) == 1){
    digitalWrite(buzzer, HIGH);
    Serial.println("buzzering on because vandal");
  }else if ((digitalRead(lm1) && digitalRead(lm2)) && !command_flag)  {
//    digitalWrite(buzzer, HIGH);
//    Serial.println("buzzering on because vandal");
  }else{
    digitalWrite(buzzer, LOW);
  }

}

get_data_from_gateway(); 

if(booking_command == "0"){
    if(digitalRead(lm1) == 0 && digitalRead(lm2) == 0){
        opening();
        EEPROM.write(status_lockey_addr, 0);
        state = "0";
        command_flag = 1;
        booking_command = "1";
        publish_data("ao");
        delay(close_time);
    }
  }

Serial.print("command flag: ");
Serial.println(command_flag);

if(millis() - previousTime >= send_interval){ //send periodik
    obstacle =  distance();
    publish_data("pr");
    previousTime = millis();
    Serial.println("data published");
    delay(500);

  }else{
    Serial.println("waiting to publish");
  }

if(restart_flag == 1){
    obstacle = distance();
    delay(50);
    ESP.restart();
  }
}
