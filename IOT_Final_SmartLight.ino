#define BLYNK_TEMPLATE_ID   "TMPL6JCmdshK_"
#define BLYNK_TEMPLATE_NAME "IOT"
#define BLYNK_AUTH_TOKEN    "WCTpGA0TuyRI4P8sxD8WNtMD-e4JXQHP"

// Thêm thư viện ESP8266 và Blynk
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>

// --- CẤU HÌNH BLYNK VÀ WIFI ---
char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "Dinhthanh";     
char pass[] = "13112006"; 

// --- CẤU HÌNH CHÂN (PINS)  ---
#define LED_HIENT 14 // GPIO14 (D5) - LED Đèn Hiên
#define LED_NHAT  12 // GPIO12 (D6) - LED Đèn Nhà

#define PIR_PIN     5  // GPIO5 (D1) - Cảm biến chuyển động
#define LDR_PIN     A0 // Chân Analog

// CÔNG TẮC ĐÈN NHÀ
#define SWITCH_NHAT  0 // GPIO0 (D3) - Công tắc Đèn Nhà

// --- CÁC THAM SỐ CẢM BIẾN/THỜI GIAN ---
const int NGUONG_SANG = 700;   
const long PIR_DELAY = 10000;  

// --- BIẾN TRẠNG THÁI ---
bool denHien_trangThai = false; 
bool denNha_trangThai = false;  
long pir_lastDetected = 0;      

// --- HÀM BLYNK VIRTUAL PIN ---
// V1 cho Đèn Hiên (Kiểm soát tự động và thủ công qua Blynk)
BLYNK_WRITE(V1) {
  denHien_trangThai = param.asInt();
  digitalWrite(LED_HIENT, denHien_trangThai ? HIGH : LOW);
}

// V2 cho Đèn Nhà (Kiểm soát tự động, thủ công qua Blynk và công tắc vật lý)
BLYNK_WRITE(V2) {
  denNha_trangThai = param.asInt();
  digitalWrite(LED_NHAT, denNha_trangThai ? HIGH : LOW);
}

// --- HÀM TIMER (Định kỳ gửi dữ liệu và kiểm tra) ---
BlynkTimer timer;

void checkAndControlLights() {
  // 1. Cảm biến ánh sáng (LDR) - Đèn Hiên
  int lightValue = analogRead(LDR_PIN);
  Blynk.virtualWrite(V0, lightValue); 

  // Logic: Trời sáng (> NGUONG_SANG) -> Tắt đèn
  if (lightValue > NGUONG_SANG) {
    if (!denHien_trangThai) { 
      denHien_trangThai = true;
      digitalWrite(LED_HIENT, HIGH); 
      Blynk.virtualWrite(V1, 1); 
    }
  } else {
    // Trời tối (<= NGUONG_SANG) -> BẬTBẬT đèn
    if (denHien_trangThai) { 
      denHien_trangThai = false;
      digitalWrite(LED_HIENT, LOW); 
      Blynk.virtualWrite(V1, 0); 
    }
  }

  // 2. Cảm biến chuyển động (PIR) - Đèn Nhà
  int pirState = digitalRead(PIR_PIN);
  
  if (pirState == HIGH) {
    pir_lastDetected = millis();
    if (!denNha_trangThai) {
      denNha_trangThai = true;
      digitalWrite(LED_NHAT, HIGH); 
      Blynk.virtualWrite(V2, 1); 
    }
  }

  if (denNha_trangThai && (millis() - pir_lastDetected > PIR_DELAY)) {
    denNha_trangThai = false;
    digitalWrite(LED_NHAT, LOW); 
    Blynk.virtualWrite(V2, 0); 
  }
}

void checkSwitches() {
  // 3. Kiểm tra Công tắc Đèn Nhà 
  
  // Kiểm tra Công tắc Đèn Nhà
  if (digitalRead(SWITCH_NHAT) == LOW) {
    // Đảo trạng thái đèn nhà
    denNha_trangThai = !denNha_trangThai;
    digitalWrite(LED_NHAT, denNha_trangThai ? HIGH : LOW);
    Blynk.virtualWrite(V2, denNha_trangThai ? 1 : 0);
    
    // Nếu bật thủ công, reset bộ đếm PIR
    if (denNha_trangThai) {
      pir_lastDetected = millis(); 
    }
    delay(500);
  }
}

void setup() {
  // Cấu hình chân IO
  pinMode(LED_HIENT, OUTPUT);
  pinMode(LED_NHAT, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  
  // Chỉ còn INPUT_PULLUP cho công tắc đèn nhà
  pinMode(SWITCH_NHAT, INPUT_PULLUP);
  
  digitalWrite(LED_HIENT, LOW); 
  digitalWrite(LED_NHAT, LOW);

  // Kết nối WiFi và Blynk
  Blynk.begin(auth, ssid, pass);

  // Thiết lập Timer
  timer.setInterval(100L, checkAndControlLights); 
  timer.setInterval(200L, checkSwitches);         
}

void loop() {
  Blynk.run();
  timer.run();
}
