#include <Wire.h>
#include <LiquidCrystal.h>
#include <DFRobot_SHT3x.h>

// =====================================================
// I2C
// =====================================================

#define I2C_SDA 4
#define I2C_SCL 5

// =====================================================
// LCD 16x2
// =====================================================

#define LCD_RS 10
#define LCD_E  11
#define LCD_D4 12
#define LCD_D5 13
#define LCD_D6 14
#define LCD_D7 15

LiquidCrystal lcd(LCD_RS, LCD_E, LCD_D4, LCD_D5, LCD_D6, LCD_D7);

// =====================================================
// WENTYLATOR
// =====================================================

#define FAN_PIN 16

// Włączenie wentylatora
const float FAN_ON_TEMP = 35.0;

// Wyłączenie wentylatora
const float FAN_OFF_TEMP = 32.0;

// Wentylator po uruchomieniu musi pracować
// minimum 30 sekund
const unsigned long MIN_FAN_ON_TIME = 30000;

bool fanState = false;

unsigned long fanOnTime = 0;

// =====================================================
// SHT35
// =====================================================

// IN  = 0x45
// OUT = 0x44

DFRobot_SHT3x shtIN(&Wire, 0x45, 18);
DFRobot_SHT3x shtOUT(&Wire, 0x44, 19);

// =====================================================
// CZASY
// =====================================================

// zmiana IN / OUT na LCD co 10 sekund
const unsigned long DISPLAY_TIME = 10000;

// pomiar temperatury IN co 1 sekundę
const unsigned long TEMP_CONTROL_TIME = 1000;

// szybkość animacji wentylatora
const unsigned long FAN_ANIMATION_TIME = 250;

unsigned long previousDisplayMillis = 0;
unsigned long previousTempMillis = 0;
unsigned long previousFanAnimationMillis = 0;

// =====================================================
// Dane
// =====================================================

bool showIN = true;

float tempIN = 0.0;
float humIN = 0.0;

float tempOUT = 0.0;
float humOUT = 0.0;

// =====================================================
// WŁASNE ZNAKI LCD
// =====================================================

// Wentylator - klatka 1

byte fanFrame1[8] =
{
  B00100,
  B10101,
  B01110,
  B11111,
  B01110,
  B10101,
  B00100,
  B00000
};

// Wentylator - klatka 2

byte fanFrame2[8] =
{
  B10001,
  B01010,
  B00100,
  B11111,
  B00100,
  B01010,
  B10001,
  B00000
};

// Wentylator wyłączony - X

byte fanOFF[8] =
{
  B10001,
  B01010,
  B00100,
  B01010,
  B10001,
  B00000,
  B00000,
  B00000
};

bool fanAnimationFrame = false;

// =====================================================
// IKONA WENTYLATORA
// =====================================================

void updateFanIcon()
{
  // prawy dolny róg LCD
  lcd.setCursor(15, 1);

  if (fanState)
  {
    if (fanAnimationFrame)
    {
      lcd.write((uint8_t)0);
    }
    else
    {
      lcd.write((uint8_t)1);
    }
  }
  else
  {
    lcd.write((uint8_t)2);
  }
}

// =====================================================
// WŁĄCZENIE WENTYLATORA
// =====================================================

void fanON()
{
  if (!fanState)
  {
    fanState = true;

    digitalWrite(FAN_PIN, HIGH);

    fanOnTime = millis();

    Serial.println("WENTYLATOR: ON");

    updateFanIcon();
  }
}

// =====================================================
// WYŁĄCZENIE WENTYLATORA
// =====================================================

void fanOFF_Function()
{
  if (fanState)
  {
    fanState = false;

    digitalWrite(FAN_PIN, LOW);

    Serial.println("WENTYLATOR: OFF");

    updateFanIcon();
  }
}

// =====================================================
// STEROWANIE WENTYLATOREM
// =====================================================

void controlFan(float temperature)
{
  // ---------------------------------------------------
  // Wentylator jest WYŁĄCZONY
  // ---------------------------------------------------

  if (!fanState)
  {
    // Jeżeli temperatura przekroczyła 35°C
    // uruchom wentylator

    if (temperature >= FAN_ON_TEMP)
    {
      fanON();
    }
  }

  // ---------------------------------------------------
  // Wentylator jest WŁĄCZONY
  // ---------------------------------------------------

  else
  {
    // ile czasu pracuje wentylator?

    unsigned long fanRunningTime = millis() - fanOnTime;

    // Wentylator można wyłączyć dopiero:
    //
    // 1. gdy temperatura <= 32°C
    // 2. gdy pracował przynajmniej 30 sekund

    if (temperature <= FAN_OFF_TEMP &&
        fanRunningTime >= MIN_FAN_ON_TIME)
    {
      fanOFF_Function();
    }
  }
}

// =====================================================
// ODCZYT CZUJNIKA IN
// =====================================================

void readIN()
{
  DFRobot_SHT3x::sRHAndTemp_t data =
      shtIN.readTemperatureAndHumidity(
        shtIN.eRepeatability_High
      );

  if (data.ERR == 0)
  {
    tempIN = data.TemperatureC;
    humIN = data.Humidity;

    // Wentylator sterowany TYLKO temperaturą IN
    controlFan(tempIN);

    Serial.print("IN  T: ");
    Serial.print(tempIN, 1);

    Serial.print(" C  RH: ");
    Serial.print(humIN, 1);

    Serial.print(" %  FAN: ");

    if (fanState)
      Serial.println("ON");
    else
      Serial.println("OFF");
  }
  else
  {
    Serial.println("BLAD ODCZYTU SHT35 IN");
  }
}

// =====================================================
// ODCZYT CZUJNIKA OUT
// =====================================================

void readOUT()
{
  DFRobot_SHT3x::sRHAndTemp_t data =
      shtOUT.readTemperatureAndHumidity(
        shtOUT.eRepeatability_High
      );

  if (data.ERR == 0)
  {
    tempOUT = data.TemperatureC;
    humOUT = data.Humidity;

    Serial.print("OUT T: ");
    Serial.print(tempOUT, 1);

    Serial.print(" C  RH: ");
    Serial.print(humOUT, 1);

    Serial.println(" %");
  }
  else
  {
    Serial.println("BLAD ODCZYTU SHT35 OUT");
  }
}

// =====================================================
// WYŚWIETLANIE LCD
// =====================================================

void updateLCD()
{
  float temperature;
  float humidity;

  if (showIN)
  {
    temperature = tempIN;
    humidity = humIN;
  }
  else
  {
    temperature = tempOUT;
    humidity = humOUT;
  }

  // ===================================================
  // LINIA 1
  //
  // T: 23.5°C    IN
  // ===================================================

  lcd.setCursor(0, 0);

  lcd.print("T:");

  // Dzięki temu liczby mają stałą szerokość
  // i nie zostają stare cyfry na LCD

  if (temperature >= 0 && temperature < 10)
  {
    lcd.print(" ");
  }

  lcd.print(temperature, 1);

  lcd.write((uint8_t)223);
  lcd.print("C");

  // wyczyść środek pierwszego wiersza
  lcd.setCursor(9, 0);
  lcd.print("    ");

  // wyczyść stare IN/OUT
  lcd.setCursor(13, 0);
  lcd.print("   ");

  // prawy górny róg

  if (showIN)
  {
    lcd.setCursor(14, 0);
    lcd.print("IN");
  }
  else
  {
    lcd.setCursor(13, 0);
    lcd.print("OUT");
  }

  // ===================================================
  // LINIA 2
  //
  // RH: 48.2%      [FAN]
  // ===================================================

  lcd.setCursor(0, 1);

  lcd.print("RH:");

  if (humidity < 10)
  {
    lcd.print(" ");
  }

  lcd.print(humidity, 1);

  lcd.print("%");

  // wyczyść pozostałą część wiersza,
  // ale NIE ostatnią pozycję

  lcd.setCursor(9, 1);
  lcd.print("      ");

  // ikonka wentylatora
  updateFanIcon();
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
  Serial.begin(115200);

  // ===================================================
  // Wentylator
  // ===================================================

  pinMode(FAN_PIN, OUTPUT);

  digitalWrite(FAN_PIN, LOW);

  fanState = false;

  // ===================================================
  // LCD
  // ===================================================

  lcd.begin(16, 2);

  // własne znaki LCD

  lcd.createChar(0, fanFrame1);
  lcd.createChar(1, fanFrame2);
  lcd.createChar(2, fanOFF);

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Start...");

  // ===================================================
  // I2C
  // ===================================================

  Wire.setSDA(I2C_SDA);
  Wire.setSCL(I2C_SCL);

  Wire.begin();

  Wire.setClock(100000);

  delay(500);

  // ===================================================
  // SHT35 IN
  // ===================================================

  Serial.println("Start SHT35 IN 0x45");

  if (shtIN.begin() != 0)
  {
    Serial.println("BLAD SHT35 IN");

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("BLAD SHT IN");

    delay(2000);
  }
  else
  {
    Serial.println("SHT35 IN OK");
  }

  // ===================================================
  // SHT35 OUT
  // ===================================================

  Serial.println("Start SHT35 OUT 0x44");

  if (shtOUT.begin() != 0)
  {
    Serial.println("BLAD SHT35 OUT");

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("BLAD SHT OUT");

    delay(2000);
  }
  else
  {
    Serial.println("SHT35 OUT OK");
  }

  // ===================================================
  // Pierwsze pomiary
  // ===================================================

  readIN();

  readOUT();

  lcd.clear();

  updateLCD();

  previousDisplayMillis = millis();
  previousTempMillis = millis();
  previousFanAnimationMillis = millis();
}

// =====================================================
// LOOP
// =====================================================

void loop()
{
  unsigned long currentMillis = millis();

  // ===================================================
  // ODCZYT TEMPERATURY IN CO 1 SEKUNDĘ
  // ===================================================

  if (currentMillis - previousTempMillis >= TEMP_CONTROL_TIME)
  {
    previousTempMillis = currentMillis;

    readIN();

    // Jeżeli wyświetlany jest ekran IN,
    // aktualizujemy wartości na LCD

    if (showIN)
    {
      updateLCD();
    }
  }

  // ===================================================
  // ZMIANA IN / OUT CO 10 SEKUND
  // ===================================================

  if (currentMillis - previousDisplayMillis >= DISPLAY_TIME)
  {
    previousDisplayMillis = currentMillis;

    showIN = !showIN;

    // Przy przejściu na OUT pobierz świeży pomiar

    if (!showIN)
    {
      readOUT();
    }

    updateLCD();
  }

  // ===================================================
  // ANIMACJA WENTYLATORA
  // ===================================================

  if (currentMillis - previousFanAnimationMillis >=
      FAN_ANIMATION_TIME)
  {
    previousFanAnimationMillis = currentMillis;

    // Animujemy tylko wtedy,
    // gdy wentylator rzeczywiście pracuje

    if (fanState)
    {
      fanAnimationFrame = !fanAnimationFrame;

      updateFanIcon();
    }
  }
}