# 🔥 Smart Home Fire Detection & Auto-Emergency System (STM32F4 + ESP32-CAM AI)

Hệ thống nhà thông minh giám sát môi trường, phát hiện cháy nổ đa tầng và tự động ứng cứu theo thời gian thực. Hệ thống kết hợp **AI thị giác máy tính tại biên trên ESP32-CAM** (tích hợp Web cấu hình Wi-Fi động) với **vi điều khiển trung tâm STM32F401 chạy FreeRTOS**, cụm cảm biến môi trường, **module SIM 4G gọi điện khẩn cấp** và **cơ cấu Servo tự động mở cửa thoát hiểm**.

![MCU](https://img.shields.io/badge/MCU-STM32F401CC%20%7C%20ESP32--CAM-0284C7?style=flat-square)
![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS%20(CMSIS--RTOS%20v2)-0F2C59?style=flat-square)
![Edge AI](https://img.shields.io/badge/Edge%20AI-ESP32--CAM%20Fire%20Detection-DC2626?style=flat-square)
![Telecom](https://img.shields.io/badge/4G%20SIM-Auto%20Voice%20Call%20Alert-16A34A?style=flat-square)

---

## 📌 Kiến trúc tổng thể hệ thống

Hệ thống hoạt động theo mô hình **Dual-MCU** giao tiếp qua chuẩn **UART**, tách biệt tác vụ suy luận AI hình ảnh nặng và tác vụ điều khiển phần cứng thời gian thực:

```text
+--------------------------------------------+         UART         +-----------------------------------------------+
|          ESP32-CAM Node (/essp)            | ===================> |     STM32F401 Main Node (/Hethongcambienv3)   |
|                                            |   (Tín hiệu báo cháy)|                                               |
| • Chạy model AI tự train nhận diện lửa     |                      | • Đọc cảm biến khói/gas MQ-2                  |
| • Phát Web Server cấu hình Wi-Fi động      |                      | • Đọc cảm biến lửa (Flame Sensor)           |
|   (nhập SSID/Pass trên Web, không hardcode)|                      | • Đọc nhiệt độ & độ ẩm DHT11                  |
| • Truyền cảnh báo qua UART sang STM32      |                      | • Xử lý đa nhiệm thời gian thực (FreeRTOS)    |
+--------------------------------------------+                      | • Kích hoạt SIM 4G gọi điện cho chủ nhà     |
                                                                    | • Điều khiển Servo tự động mở cửa mô hình     |
                                                                    +-----------------------------------------------+
