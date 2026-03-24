#include <RtcDS1302.h>

// Dùng đúng các chân bạn đã nối
ThreeWire myWire(19, 18, 21);
RtcDS1302<ThreeWire> Rtc(myWire);

void setup() {
  Serial.begin(9600);
  Serial.println("--- CHUONG TRINH NAP THOI GIAN RTC ---");

  // Dùng Rtc.Begin() như thư viện của bạn yêu cầu
  Rtc.Begin(); 
  Serial.println("Da khoi dong RTC...");

  // Tạo một đối tượng thời gian từ lúc bạn bấm "Biên dịch"
  // __DATE__ và __TIME__ là thời gian trên máy tính của bạn
  RtcDateTime compileTime = RtcDateTime(__DATE__, __TIME__);

  // GHI THỜI GIAN NÀY vào module DS1302
  Rtc.SetDateTime(compileTime);

  Serial.println("!!! DA NAP THOI GIAN THANH CONG !!!");
  
  // In thời gian vừa nạp ra để kiểm tra
  Serial.print("Thoi gian da nap: ");
  Serial.print(compileTime.Day());
  Serial.print("/");
  Serial.print(compileTime.Month());
  Serial.print("/");
  Serial.print(compileTime.Year());
  Serial.print(" ");
  Serial.print(compileTime.Hour());
  Serial.print(":");
  Serial.print(compileTime.Minute());
  Serial.print(":");
  Serial.println(compileTime.Second());
}

void loop() {
  // Không làm gì cả
}