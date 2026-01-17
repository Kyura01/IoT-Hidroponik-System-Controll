#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pin definitions
#define TDS_PIN 34
#define SDA_PIN 21
#define SCL_PIN 22

// LCD I2C address
LiquidCrystal_I2C lcd(0x27, 16, 2);

// TDS threshold
const float thresholdTDS = 400;

// Timing variables
unsigned long prevMillis = 0;
const unsigned long tdsInterval = 1000; // Baca TDS setiap 1 detik

// Averaging variables untuk stabilisasi
#define SAMPLE_COUNT 30
int analogBuffer[SAMPLE_COUNT];
int analogBufferIndex = 0;
bool bufferFilled = false;

void setup() {
  Serial.begin(115200);
  
  // Inisialisasi I2C
  Wire.begin(SDA_PIN, SCL_PIN);
  
  // Inisialisasi LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  
  // Tampilan awal
  lcd.setCursor(0, 0);
  lcd.print("TDS Meter ESP32");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(2000);
  lcd.clear();
  
  pinMode(TDS_PIN, INPUT);
  
  // Inisialisasi buffer
  for(int i = 0; i < SAMPLE_COUNT; i++) {
    analogBuffer[i] = 0;
  }
  
  Serial.println("=== TDS Sensor Ready ===");
}

void loop() {
  // Sampling setiap 40ms untuk mengisi buffer
  static unsigned long samplingTime = millis();
  if (millis() - samplingTime > 40) {
    analogBuffer[analogBufferIndex] = analogRead(TDS_PIN);
    analogBufferIndex++;
    if (analogBufferIndex == SAMPLE_COUNT) {
      analogBufferIndex = 0;
      bufferFilled = true;
    }
    samplingTime = millis();
  }
  
  // Tampilkan hasil setiap 1 detik setelah buffer terisi
  unsigned long currMillis = millis();
  if (currMillis - prevMillis >= tdsInterval && bufferFilled) {
    prevMillis = currMillis;
    
    // Copy buffer untuk sorting
    int analogBufferTemp[SAMPLE_COUNT];
    for (int i = 0; i < SAMPLE_COUNT; i++) {
      analogBufferTemp[i] = analogBuffer[i];
    }
    
    // Sorting (Bubble Sort)
    for (int i = 0; i < SAMPLE_COUNT - 1; i++) {
      for (int j = i + 1; j < SAMPLE_COUNT; j++) {
        if (analogBufferTemp[i] > analogBufferTemp[j]) {
          int temp = analogBufferTemp[i];
          analogBufferTemp[i] = analogBufferTemp[j];
          analogBufferTemp[j] = temp;
        }
      }
    }
    
    // Ambil nilai median (buang 20% tertinggi dan terendah)
    float sum = 0;
    int validSamples = 0;
    for (int i = SAMPLE_COUNT / 10; i < SAMPLE_COUNT - SAMPLE_COUNT / 10; i++) {
      sum += analogBufferTemp[i];
      validSamples++;
    }
    
    // Hitung rata-rata dari nilai median
    int tdsValue = sum / validSamples;
    
    // Konversi ke voltage
    float tdsvoltage = tdsValue * (3.3 / 4095.0);
    
    // Formula konversi voltage ke TDS (ppm)
    float tds = (133.42 * tdsvoltage * tdsvoltage * tdsvoltage 
                - 255.86 * tdsvoltage * tdsvoltage 
                + 857.39 * tdsvoltage) * 0.5;
    
    // Tampilkan di Serial Monitor
    Serial.print("Raw ADC (Avg): ");
    Serial.print(tdsValue);
    Serial.print(" | Voltage: ");
    Serial.print(tdsvoltage, 3);
    Serial.print(" V | TDS: ");
    Serial.print(tds, 1);
    Serial.println(" ppm");
    
    // Tampilkan di LCD
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("TDS Value:");
    
    lcd.setCursor(0, 1);
    lcd.print(tds, 1);
    lcd.print(" ppm");
    
    // Tampilkan status kualitas air
    lcd.setCursor(11, 1);
    if (tds < thresholdTDS) {
      lcd.print("LOW ");
    } else if (tds < 600) {
      lcd.print("OK  ");
    } else {
      lcd.print("HIGH");
    }
  }
}