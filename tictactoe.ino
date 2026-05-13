#include <WiFi.h>
#include <PubSubClient.h>
#include <string.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <Keypad.h>

char keys[4][4] = {
 {'1', '2', '3', 'A'},
 {'4', '5', '6', 'B'},
 {'7', '8', '9', 'C'},
 {'*', '0', '#', 'D'}
};

char boardDisplay[] = "   |   |   ";

char playerMode = '1';

byte rowPins[4] = {25, 26, 27, 14}; // connect to the row pinouts of the keypad
byte colPins[4] = {13, 21, 22, 13}; // connect to the column pinouts of the keypad

Keypad myKeypad = Keypad(makeKeymap(keys), rowPins, colPins, 4, 4);

#define SDA 33 //Define SDA pins
#define SCL 32 //Define SCL pins
LiquidCrystal_I2C lcd(0x27,16,2);

void callback(char* topic, byte* payload, unsigned int length) {
  if (strcmp(topic, "tictactoe/board") == 0 && playerMode == '2') {  
    Serial.print("Starting callback\n");
    char msg[length] = "";
    for (int i = 0; i < length; i++) {
      msg[i] = (char)payload[i];
      msg[i+1] = '\0';
    }
    boardDisplay[0] = msg[0];
    boardDisplay[1] = msg[1];
    boardDisplay[2] = msg[2];
    boardDisplay[4] = msg[3];
    boardDisplay[5] = msg[4];
    boardDisplay[6] = msg[5];
    boardDisplay[8] = msg[6];
    boardDisplay[9] = msg[7];
    boardDisplay[10] = msg[8];
    Serial.print(boardDisplay);
    lcd.setCursor(0,0);
    lcd.print(boardDisplay);
    lcd.setCursor(0,1);
    lcd.print("1-9: Req. Move  ");
  } else if (strcmp(topic, "tictactoe/winner") == 0 && playerMode == '2') {
    for (int c = 0; c < 11; c++) {
      if (c != 3 && c != 7) {
        boardDisplay[c] = ' ';
      }
    }
    if ((char)payload[0] == 'X') {
      lcd.setCursor(0,1);
      lcd.print("Win! Play again");
    } else if ((char)payload[0] == 'O') {
      lcd.setCursor(0,1);
      lcd.print("Lose! Play again");
    } else {
      lcd.setCursor(0,1);
      lcd.print("Draw! Play again");
    }
  } else if (strcmp(topic, "tictactoe/modealert") == 0) {
    playerMode = (char)payload[0];
    if (playerMode == '2') {
      lcd.setCursor(0,0);
      lcd.print(boardDisplay);
      lcd.setCursor(0,1);
      lcd.print("1-9: Req. Move  ");
    } else {
      lcd.setCursor(0,0);
      lcd.print(boardDisplay);
      lcd.setCursor(0,1);
      lcd.print("Wait for player");
    }
  }
  //lcd.setCursor(0,0);
  //lcd.print(msg);
  /*if (strcmp(msg, "ON") == 0) {
    digitalWrite(PIN_LED, HIGH);
  }
  if (strcmp(msg, "OFF") == 0) {
    digitalWrite(PIN_LED, LOW);
  }*/
}

WiFiClient wifiClient;
PubSubClient client("gecs2600.duckdns.org", 1883, wifiClient);

void requestMove(char key) {
  switch (key) {
    case '1':
      client.publish("tictactoe/moves", "X00");
      break;
    case '2':
      client.publish("tictactoe/moves", "X01");
      break;
    case '3':
      client.publish("tictactoe/moves", "X02");
      break;
    case '4':
      client.publish("tictactoe/moves", "X10");
      break;
    case '5':
      client.publish("tictactoe/moves", "X11");
      break;
    case '6':
      client.publish("tictactoe/moves", "X12");
      break;
    case '7':
      client.publish("tictactoe/moves", "X20");
      break;
    case '8':
      client.publish("tictactoe/moves", "X21");
      break;
    case '9':
      client.publish("tictactoe/moves", "X22");
      break;
    default:
      Serial.print("Invalid move\n");
      break;
  }
}

void reconnect() {
  while (!client.connected()) {
    if(client.connect("esp32")) {
      client.subscribe("tictactoe/board");
      client.subscribe("tictactoe/winner");
      client.subscribe("tictactoe/modealert");
      Serial.print("Subscribed to topic");
    } else {
      delay(5000);
    }
  }
}

void setup() {
 Serial.begin(921600);
 Wire.begin(SDA, SCL); // attach the IIC pin
 if (!i2CAddrTest(0x27)) {
 lcd = LiquidCrystal_I2C(0x3F, 16, 2);
 }
 lcd.init(); // LCD driver initialization
 lcd.backlight(); // Open the backlight
 //lcd.setCursor(0,0); // Move the cursor to row 0, column 0
 // lcd.print("hello, world!"); // The print content is displayed on the LCD

 client.setCallback(callback);
 WiFi.begin("WIFI_HOSTNAME", "WIFI_PASSWORD");
 delay(1500);
 Serial.print("Attempted connection\n");
 lcd.setCursor(0,0);
 lcd.print(boardDisplay);
 lcd.setCursor(0,1);
 lcd.print("Wait for player");
}

void loop() {
 /*lcd.setCursor(0,1); // Move the cursor to row 1, column 0
 lcd.print("Counter:"); // The count is displayed every second
 lcd.print(millis() / 1000);
 delay(1000);*/
 if (!client.connected()) {
  reconnect();
 }
 char keyPressed = myKeypad.getKey();
 if (keyPressed && playerMode == '2') {
  Serial.print(keyPressed);
  requestMove(keyPressed);
 }
 client.loop();
}

bool i2CAddrTest(uint8_t addr) {
 Wire.begin();
 Wire.beginTransmission(addr);
 if (Wire.endTransmission() == 0) {
 return true;
 }
 return false;
}