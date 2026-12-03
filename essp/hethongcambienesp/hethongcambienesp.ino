#include <WiFi.h>
#include <WebServer.h>

// Tên WiFi do chính ESP32 phát ra để bạn dùng điện thoại kết nối vào
const char* ap_ssid = "ESP32_Config_WiFi";  
const char* ap_password = ""; // Để trống mật khẩu cho dễ test

WebServer server(80); // Khởi tạo web server

void setup() {
  Serial.begin(115200);
  delay(1000);

  // 1. CÀI ĐẶT CHẾ ĐỘ PHÁT WIFI (Access Point) ĐỂ BẠN KẾT NỐI ĐIỆN THOẠI VÀO
  WiFi.mode(WIFI_AP_STA); // ESP32 vừa phát WiFi, vừa có thể nhận WiFi
  WiFi.softAP(ap_ssid, ap_password);

  Serial.println("\n--- Đã khởi tạo điểm phát WiFi ---");
  Serial.print("Tên WiFi (SSID): "); Serial.println(ap_ssid);
  Serial.print("IP để vào web: "); Serial.println(WiFi.softAPIP());

  // 2. KHỞI ĐỘNG WEB SERVER NGAY LẬP TỨC (Không chờ kết nối)
  server.on("/", HTTP_GET, handleRoot);  
  server.on("/connect", HTTP_POST, handleWiFiConnection);  

  server.begin();
  Serial.println("Web server đã chạy! Hãy lấy điện thoại kết nối vào WiFi 'ESP32_Config_WiFi' và truy cập 192.168.4.1");
}

void loop() {
  server.handleClient();  // Xử lý các yêu cầu HTTP liên tục
}

// Hàm hiển thị trang chủ
void handleRoot() {
  String html = "<html><head><meta charset='UTF-8'><title>Cấu hình WiFi</title></head><body>";
  html += "<h1>Kết nối WiFi cho ESP32</h1>";
  html += "<form action='/connect' method='POST'>";
  html += "Tên WiFi nhà bạn: <input type='text' name='ssid' required><br><br>";
  html += "Mật khẩu: <input type='password' name='password'><br><br>";
  html += "<input type='submit' value='Lưu và Kết nối'>";
  html += "</form></body></html>";

  server.send(200, "text/html", html);
}

// Hàm xử lý khi bạn bấm nút "Lưu và Kết nối"
void handleWiFiConnection() {
  String new_ssid = server.arg("ssid");  
  String new_password = server.arg("password");  

  // Báo cho trình duyệt biết là đã nhận thông tin
  server.send(200, "text/html", "<html><head><meta charset='UTF-8'></head><body><h1>Đang kết nối tới: " + new_ssid + "</h1><p>Vui lòng xem kết quả trên Serial Monitor của máy tính!</p></body></html>");

  Serial.print("\nBắt đầu kết nối tới WiFi nhà bạn: ");
  Serial.println(new_ssid);

  // ESP32 tiến hành kết nối WiFi mới
  WiFi.begin(new_ssid.c_str(), new_password.c_str());  
  
  unsigned long startTime = millis();
  
  // Chờ tối đa 10 giây để tránh bị treo vĩnh viễn
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nKết nối THÀNH CÔNG!");
    Serial.print("IP mạng nhà bạn cấp cho ESP32: ");
    Serial.println(WiFi.localIP());  
  } else {
    Serial.println("\nKết nối THẤT BẠI! Hãy kiểm tra lại mật khẩu hoặc đảm bảo WiFi nhà bạn là chuẩn 2.4GHz.");
    WiFi.disconnect(); // Ngắt kết nối lỗi để làm lại từ đầu
  }
}