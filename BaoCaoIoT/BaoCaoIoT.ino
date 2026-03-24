#define BLYNK_TEMPLATE_ID "TMPL6eWio5sNm"
#define BLYNK_TEMPLATE_NAME "dieukhienled"
#define BLYNK_AUTH_TOKEN "baJNDUR3ciAfnp2x9h-T6AqvLtpnF6KC"

#include <DHT.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <RtcDS1302.h>

// --- Khai báo Timer ---
BlynkTimer timer;

// --- Khai báo chân kết nối Module RTC ---
ThreeWire dayTinHieu(19, 18, 21); // DAT, CLK, RST
RtcDS1302<ThreeWire> dongHoRTC(dayTinHieu);

// --- ĐỊNH NGHĨA CÁC CHÂN (PIN) ---
#define CHAN_CB_MUA 23
#define CHAN_CB_DAT 34
#define CHAN_CB_DHT 15
#define KIEU_DHT DHT11
#define CHAN_LED_DO 13
#define CHAN_LED_XANH_LA 12
#define CHAN_LED_XANH_DUONG 14
#define CHAN_RELAY_BOM 22

// --- CÁC CHÂN VẬT LÝ KHÁC ---
#define CHAN_NUT_CHE_DO 25 
#define CHAN_LED_BAO_AUTO 26      
#define CHAN_NUT_BOM 27  

// --- LED CHỈ THỊ TRẠNG THÁI CẦN TƯỚI ---
#define CHAN_LED_CAN_TUOI 4   // Sáng khi cần tưới (Đất khô)
#define CHAN_LED_DU_NUOC 5    // Sáng khi đủ nước (Đất ẩm)

// --- Widget trên Blynk ---
WidgetLED ledAutoTrenApp(V9);   
WidgetLED ledCanTuoiTrenApp(V12); // LED trên App báo cần tưới
WidgetLED ledDuNuocTrenApp(V13);  // LED trên App báo đủ nước

// --- Biến toàn cục (Cài đặt & Trạng thái) ---
bool che_do_tu_dong = true;     
bool trang_thai_bom = false;   
int nguong_do_am_dat = 30;     // V8 - Ngưỡng ẩm đất
int gioi_han_nhiet_do = 28;    // V5 - Ngưỡng nhiệt độ
int nguong_mua_am = 80;        // V11 - Ngưỡng độ ẩm để xác nhận mưa

// --- Biến xử lý chống dội nút ---
int trangThaiNutCheDo = LOW; 
int trangThaiNutBom = LOW; 
int lanDocNutCheDoTruoc = LOW;
int lanDocNutBomTruoc = LOW;
unsigned long thoiGianChongRungCheDo = 0;
unsigned long thoiGianChongRungBom = 0;
unsigned long treChongRung = 50;

char auth[] = "baJNDUR3ciAfnp2x9h-T6AqvLtpnF6KC";
char tenWifi[] = "lequang";
char matKhauWifi[] = "00000000";

DHT dht(CHAN_CB_DHT, KIEU_DHT);

// --- Hàm điều khiển màu LED RGB ---
void datMauLed(int Do, int XanhLa, int XanhDuong){
  analogWrite(CHAN_LED_DO, Do);
  analogWrite(CHAN_LED_XANH_LA, XanhLa);
  analogWrite(CHAN_LED_XANH_DUONG, XanhDuong);
}

// --- Cập nhật trạng thái chế độ (Auto/Manual) ---
void capNhatTrangThaiCheDo() {
  if (che_do_tu_dong) {
    digitalWrite(CHAN_LED_BAO_AUTO, HIGH);
    ledAutoTrenApp.on();
    Serial.println("Che do: TU DONG (Auto)");
    // Khi chuyển sang Auto, tắt bơm ngay để đảm bảo an toàn
    if(trang_thai_bom) {
        trang_thai_bom = false;
        digitalWrite(CHAN_RELAY_BOM, LOW);
        Blynk.virtualWrite(V0, 0);
    }
  } else {
    digitalWrite(CHAN_LED_BAO_AUTO, LOW);
    ledAutoTrenApp.off();
    Serial.println("Che do: THU CONG (Manual)");
  }
  Blynk.virtualWrite(V7, che_do_tu_dong);
}

// --- Điều khiển Relay Bơm ---
void datTrangThaiBom(bool trangThaiMoi) {
  if (trang_thai_bom != trangThaiMoi) {
    trang_thai_bom = trangThaiMoi;
    digitalWrite(CHAN_RELAY_BOM, trang_thai_bom);
    Blynk.virtualWrite(V0, trang_thai_bom); 
  }
}

// --- CÁC HÀM NHẬN DỮ LIỆU TỪ BLYNK (BLYNK_WRITE) ---
BLYNK_WRITE(V0){ // Nút bấm bơm trên App
  if (!che_do_tu_dong) datTrangThaiBom(param.asInt());
  else Blynk.virtualWrite(V0, trang_thai_bom); // Nếu đang Auto thì không cho chỉnh tay
}
BLYNK_WRITE(V7) { che_do_tu_dong = param.asInt(); capNhatTrangThaiCheDo(); }
BLYNK_WRITE(V8) { nguong_do_am_dat = param.asInt(); Serial.print("Nguong Dat: "); Serial.println(nguong_do_am_dat); }
BLYNK_WRITE(V5) { gioi_han_nhiet_do = param.asInt(); Serial.print("Nguong Nhiet: "); Serial.println(gioi_han_nhiet_do); }
BLYNK_WRITE(V11) { nguong_mua_am = param.asInt(); Serial.print("Nguong Do Am Mua: "); Serial.println(nguong_mua_am); }

// --- Gửi dữ liệu cảm biến & Điều khiển đèn báo ---
void guiDuLieuCamBien() {
  RtcDateTime hienTai = dongHoRTC.GetDateTime(); 
  char chuoiThoiGian[20];
  snprintf_P(chuoiThoiGian, sizeof(chuoiThoiGian), PSTR("%02u:%02u:%02u"), 
             hienTai.Hour(), hienTai.Minute(), hienTai.Second());
  Blynk.virtualWrite(V4, chuoiThoiGian); 

  int giaTriDatAnalog = analogRead(CHAN_CB_DAT);
  
  // --- Map giá trị (4095->2400 tương ứng 0->100%) ---
  int doAmDat = map(giaTriDatAnalog, 4095, 2400, 0, 100);
  
  // --- Giới hạn giá trị trong khoảng 0-100 ---
  if (doAmDat > 100) doAmDat = 100;
  if (doAmDat < 0) doAmDat = 0;
  
  // [CẬP NHẬT] ĐIỀU KHIỂN LED CHỈ THỊ (VẬT LÝ & APP)
  if (doAmDat < nguong_do_am_dat) {
    // Đất khô -> Cần tưới
    digitalWrite(CHAN_LED_CAN_TUOI, HIGH); // Bật LED đỏ vật lý
    digitalWrite(CHAN_LED_DU_NUOC, LOW);   // Tắt LED xanh vật lý
    
    ledCanTuoiTrenApp.on(); // Bật LED đỏ trên App (V12)
    ledDuNuocTrenApp.off(); // Tắt LED xanh trên App (V13)
  } else {
    // Đất đủ ẩm
    digitalWrite(CHAN_LED_CAN_TUOI, LOW);  // Tắt LED đỏ vật lý
    digitalWrite(CHAN_LED_DU_NUOC, HIGH);  // Bật LED xanh vật lý
    
    ledCanTuoiTrenApp.off(); // Tắt LED đỏ trên App (V12)
    ledDuNuocTrenApp.on();   // Bật LED xanh trên App (V13)
  }

  float nhietDo = dht.readTemperature();
  float doAmKhongKhi = dht.readHumidity();

  int giaTriMuaTho = digitalRead(CHAN_CB_MUA); 
  bool camBienUot = (giaTriMuaTho == 0);
  bool duDoAmDeMua = (!isnan(doAmKhongKhi) && doAmKhongKhi > nguong_mua_am);

  if (camBienUot && duDoAmDeMua) Blynk.virtualWrite(V6, "Dang MUA (That)"); 
  else if (camBienUot && !duDoAmDeMua) Blynk.virtualWrite(V6, "Suong/Nhieu (Gia)"); 
  else Blynk.virtualWrite(V6, "Khong mua");

  if (!isnan(doAmKhongKhi) && !isnan(nhietDo)){
    Blynk.virtualWrite(V1, nhietDo);
    Blynk.virtualWrite(V2, doAmKhongKhi);
    Blynk.virtualWrite(V3, doAmDat);
  }
}

// HỆ THỐNG ĐIỀU KHIỂN TỰ ĐỘNG
void heThongTuDong() {
  RtcDateTime hienTai = dongHoRTC.GetDateTime(); 
  int gio = hienTai.Hour();
  int phut = hienTai.Minute();

  // Đổi màu LED RGB theo giờ (Sáng: Xanh, Tối: Đỏ)
  if (gio >= 6 && gio < 18) datMauLed(0, 255, 0); 
  else datMauLed(255, 0, 0); 

  if (che_do_tu_dong) {
    // Các khung giờ tưới quy định
    bool khungGio1 = (gio == 6 && phut >= 0 && phut < 10);
    bool khungGio2 = (gio == 9 && phut >= 30 && phut < 50);
    bool khungGio3 = (gio == 15 && phut >= 0 && phut < 10);
    bool khungGio4 = (gio == 18 && phut >= 0 && phut < 10);
    bool la_gio_tuoi = (khungGio1 || khungGio2 || khungGio3 || khungGio4);

    if (la_gio_tuoi) {
      
      int giaTriDatAnalog = analogRead(CHAN_CB_DAT);
      
      int doAmDatHienTai = map(giaTriDatAnalog, 4095, 2400, 0, 100);
      if (doAmDatHienTai > 100) doAmDatHienTai = 100;
      if (doAmDatHienTai < 0) doAmDatHienTai = 0;

      bool dat_kho = (doAmDatHienTai < nguong_do_am_dat); 

      float nhietDoHienTai = dht.readTemperature();
      float doAmHienTai = dht.readHumidity();

    
      bool dang_mua_that = false;
      int giaTriMuaTho = digitalRead(CHAN_CB_MUA);


      if (giaTriMuaTho == 0) { 
          if (!isnan(doAmHienTai) && doAmHienTai > nguong_mua_am) dang_mua_that = true; 
      }

      // Logic Kiểm tra Nhiệt độ an toàn
      bool nhiet_do_an_toan = true;
      if (!isnan(nhietDoHienTai) && nhietDoHienTai > gioi_han_nhiet_do) {
          nhiet_do_an_toan = false; 
           if(hienTai.Second() == 0) Serial.println("AUTO: Qua nong -> Ngung tuoi");
      }

      // Điều kiện tổng hợp để bơm
      if (!dang_mua_that && dat_kho && nhiet_do_an_toan) datTrangThaiBom(HIGH); 
      else datTrangThaiBom(LOW); 
    } else {
      datTrangThaiBom(LOW);
    }
  }
}

void setup() {
  pinMode(CHAN_CB_MUA, INPUT); 
  pinMode(CHAN_CB_DAT, INPUT); 
  pinMode(CHAN_RELAY_BOM, OUTPUT);
  pinMode(CHAN_LED_DO, OUTPUT); pinMode(CHAN_LED_XANH_LA, OUTPUT); pinMode(CHAN_LED_XANH_DUONG, OUTPUT);
  pinMode(CHAN_LED_BAO_AUTO, OUTPUT); 
  pinMode(CHAN_NUT_CHE_DO, INPUT); 
  pinMode(CHAN_NUT_BOM, INPUT); 
  pinMode(CHAN_LED_CAN_TUOI, OUTPUT);
  pinMode(CHAN_LED_DU_NUOC, OUTPUT);
  
  digitalWrite(CHAN_RELAY_BOM, LOW); 
  
  Serial.begin(9600);
  dht.begin();
  Blynk.begin(auth, tenWifi, matKhauWifi);
  dongHoRTC.Begin(); 

  timer.setInterval(1000, guiDuLieuCamBien);
  timer.setInterval(2000, heThongTuDong); 

  capNhatTrangThaiCheDo(); 
  datTrangThaiBom(LOW);
  
  Blynk.syncVirtual(V5); 
  Blynk.syncVirtual(V8); 
  Blynk.syncVirtual(V11);
}

void xuLyNutNhanVatLy() {
  // --- nút Chế độ (Mode) ---
  int docNutCheDo = digitalRead(CHAN_NUT_CHE_DO);
  if (docNutCheDo != lanDocNutCheDoTruoc) thoiGianChongRungCheDo = millis();
  
  if ((millis() - thoiGianChongRungCheDo) > treChongRung) {
    if (docNutCheDo != trangThaiNutCheDo) {
      trangThaiNutCheDo = docNutCheDo;
      if (trangThaiNutCheDo == HIGH) { 
        che_do_tu_dong = !che_do_tu_dong; 
        capNhatTrangThaiCheDo(); 
      }
    }
  }
  lanDocNutCheDoTruoc = docNutCheDo;

  // --- nút Bơm (Pump) ---
  int docNutBom = digitalRead(CHAN_NUT_BOM);
  if (docNutBom != lanDocNutBomTruoc) thoiGianChongRungBom = millis();
  
  if ((millis() - thoiGianChongRungBom) > treChongRung) {
    if (docNutBom != trangThaiNutBom) {
      trangThaiNutBom = docNutBom;
      if (trangThaiNutBom == HIGH) { 
        if (!che_do_tu_dong) datTrangThaiBom(!trang_thai_bom); 
      }
    }
  }
  lanDocNutBomTruoc = docNutBom;
}

void loop() {
  Blynk.run(); 
  timer.run(); 
  xuLyNutNhanVatLy();
}