#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ================= LCD =================
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ================= DHT22 =================
#define DHT22_PIN 4
#define DHTTYPE DHT22
DHT dht22(DHT22_PIN, DHTTYPE);

// ================= LDR =================
#define LDR_AO 32
#define LDR_DO 27

// ================= SOIL =================
#define SOIL_PIN 35
#define THRESHOLD 2000

// ================= pH =================
#define DMSpin 13
#define indikator 2
#define adcPin 34

int ADC;
float lastReading;
float pH;

// ================= MOVING AVERAGE =================
#define SMA_SIZE 5

float phBuffer[SMA_SIZE] = {0};
float tempBuffer[SMA_SIZE] = {0};
float humiBuffer[SMA_SIZE] = {0};

int ldrBuffer[SMA_SIZE] = {0};
int soilBuffer[SMA_SIZE] = {0};

int bufferIndex = 0;
bool bufferFull = false;

// =================================================
// FUNGSI MOVING AVERAGE
// =================================================
float getAverageFloat(float arr[], int size)
{
  float total = 0;

  for (int i = 0; i < size; i++)
  {
    total += arr[i];
  }

  return total / size;
}

float getAverageInt(int arr[], int size)
{
  long total = 0;

  for (int i = 0; i < size; i++)
  {
    total += arr[i];
  }

  return (float)total / size;
}

void setup()
{
  Serial.begin(115200);

  // LCD
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Smart Farming");
  lcd.setCursor(0, 1);
  lcd.print("ESP32 Ready");
  delay(2000);
  lcd.clear();

  // DHT22
  dht22.begin();

  // LDR
  pinMode(LDR_DO, INPUT);

  // pH
  analogReadResolution(10);
  pinMode(DMSpin, OUTPUT);
  pinMode(indikator, OUTPUT);

  digitalWrite(DMSpin, HIGH);

  analogSetAttenuation(ADC_11db);

  Serial.println("----------------------");
  Serial.println("Monitoring");
  Serial.println("----------------------");
}

void loop()
{
  // ================= pH =================
  digitalWrite(DMSpin, LOW);
  digitalWrite(indikator, HIGH);

  delay(500);

  ADC = analogRead(adcPin);
  pH = (-0.0233 * ADC) + 12.698;

  if (pH != lastReading)
    lastReading = pH;

  if (lastReading > 14.0)
    lastReading = 0.0;

  digitalWrite(DMSpin, HIGH);
  digitalWrite(indikator, LOW);

  // ================= LDR =================
  int ldrValue = analogRead(LDR_AO);
  int lightValue = map(ldrValue, 4095, 0, 0, 4095);
  int digitalState = digitalRead(LDR_DO);

  // ================= DHT22 =================
  float humi = dht22.readHumidity();
  float tempC = dht22.readTemperature();

  if (isnan(tempC))
    tempC = 0;

  if (isnan(humi))
    humi = 0;

  // ================= SOIL =================
  int soilValue = analogRead(SOIL_PIN);

  // =================================================
  // SIMPAN DATA KE ARRAY SMA
  // =================================================
  phBuffer[bufferIndex] = lastReading;
  tempBuffer[bufferIndex] = tempC;
  humiBuffer[bufferIndex] = humi;

  ldrBuffer[bufferIndex] = lightValue;
  soilBuffer[bufferIndex] = soilValue;

  bufferIndex++;

  if (bufferIndex >= SMA_SIZE)
  {
    bufferIndex = 0;
    bufferFull = true;
  }

  // =================================================
  // HITUNG MOVING AVERAGE
  // =================================================
  float avgPH = lastReading;
  float avgTemp = tempC;
  float avgHumi = humi;
  float avgLDR = lightValue;
  float avgSoil = soilValue;

  if (bufferFull)
  {
    avgPH = getAverageFloat(phBuffer, SMA_SIZE);
    avgTemp = getAverageFloat(tempBuffer, SMA_SIZE);
    avgHumi = getAverageFloat(humiBuffer, SMA_SIZE);

    avgLDR = getAverageInt(ldrBuffer, SMA_SIZE);
    avgSoil = getAverageInt(soilBuffer, SMA_SIZE);
  }

  // =================================================
  // SERIAL MONITOR
  // =================================================
  Serial.println();
  Serial.println("===== HASIL SENSOR SMA-5 =====");

  Serial.print("pH        : ");
  Serial.println(avgPH, 2);

  Serial.print("Temp      : ");
  Serial.print(avgTemp, 2);
  Serial.println(" C");

  Serial.print("Humidity  : ");
  Serial.print(avgHumi, 2);
  Serial.println(" %");

  Serial.print("LDR       : ");
  Serial.println(avgLDR, 0);

  Serial.print("Soil      : ");
  Serial.println(avgSoil, 0);

  if (avgSoil > THRESHOLD)
  {
    Serial.println("Status Soil : KERING");
  }
  else
  {
    Serial.println("Status Soil : BASAH");
  }

  if (digitalState == HIGH)
  {
    Serial.println("Status LDR  : GELAP");
  }
  else
  {
    Serial.println("Status LDR  : TERANG");
  }

  Serial.println("----------------------");

  // =================================================
  // LCD
  // =================================================
// Konversi ADC Soil menjadi persen
int soilPercent = map((int)avgSoil, 4095, 0, 0, 90);
soilPercent = constrain(soilPercent, 0, 90);

  lcd.clear();

  lcd.setCursor(0, 0);

  lcd.print("LDR:");

  if (digitalState == HIGH)
    lcd.print("G");
  else
    lcd.print("T");

  lcd.print(" Soil:");

  if (avgSoil > THRESHOLD)
    lcd.print("K");
  else
    lcd.print("B");

  lcd.print(" ");
  lcd.print(soilPercent);
  lcd.print("%");

  lcd.setCursor(0, 1);

  lcd.print("T:");
  lcd.print(avgTemp, 0);

  lcd.print(" H:");
  lcd.print(avgHumi, 0);

  lcd.print(" pH:");
  lcd.print(avgPH, 1);

  // delay(3000);
}