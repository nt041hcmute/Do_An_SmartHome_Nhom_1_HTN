# Smart Home Embedded System

[Mô phỏng Proteus](./SmartHome_Nhom_1_HTN.pdsprj) · [Báo cáo](./docs/smart-home-docs.docx)

Đồ án mô phỏng nhà thông minh trên Proteus dùng hai AT89C52. U1 xử lý mật khẩu, chuyển chế độ ở nhà/đi vắng, cảm biến chuyển động và ánh sáng, cửa, rèm và đèn. U2 đọc nhiệt độ và khí gas, hiển thị nhiệt độ, điều khiển quạt, máy lạnh và xuất thông báo cảnh báo qua cổng nối tiếp.

This Proteus smart home project uses two AT89C52 controllers. U1 handles access control, home/away mode, motion and light sensors, the door, curtains, and lights. U2 handles temperature and gas sensing, temperature display, cooling, and serial alert messages.

## Mã nguồn và cách chạy · Source and setup

| Cấu hình Keil | Mã nguồn đang dùng | HEX sau khi build |
| --- | --- | --- |
| U1 | [Master.c](./firmware/u1/Master.c) | firmware/u1/build/master.hex |
| U2 | [Slave.c](./firmware/u2/Slave.c) | firmware/u2/build/slave.hex |

Dự án Keil có hai cấu hình riêng. U1 chỉ biên dịch `Master.c`; U2 chỉ biên dịch `Slave.c`.

1. Mở [SmartHome.uvproj](./firmware/SmartHome.uvproj) bằng Keil C51.
2. Chọn U1, nhấn F7. Chọn U2, nhấn F7.
3. Kiểm tra cả hai lần build đều báo `0 Error(s)`. Keil tạo HEX trong hai thư mục `build/` ở bảng trên.
4. Mở mạch Proteus ở liên kết đầu trang. Program File của U1 là `firmware/u1/build/master.hex`, U2 là `firmware/u2/build/slave.hex`. Xung nhịp của cả hai là 11,0592 MHz.
5. Nhấn Run để chạy mô phỏng. Sau mỗi lần sửa code, dừng Proteus, build lại cấu hình tương ứng rồi chạy lại mô phỏng.

Hai tệp HEX trong `build/` được lưu trên Git để có thể chạy Proteus ngay sau khi tải repo. Sau khi sửa mã C, hãy build lại cấu hình tương ứng và đưa tệp HEX mới vào cùng commit với mã nguồn.

The two HEX files in `build/` are tracked in Git so Proteus can run after cloning. Proteus loads `firmware/u1/build/master.hex` for U1 and `firmware/u2/build/slave.hex` for U2, both at 11.0592 MHz. After editing C code, stop the simulation, rebuild the corresponding target in Keil, and run the simulation again. Include the updated HEX file in the same commit as its source changes.

## Trạng thái cần kiểm tra · Verification status

Mã C đã có xử lý thiết bị. Ngưỡng làm mát được đồng bộ theo yêu cầu: trên 35 °C và dưới 40 °C bật quạt, từ 40 °C bật máy lạnh và tắt quạt. Điều khiển này hoạt động khi hệ thống đã mở khóa và không có cảnh báo gas.

Mô phỏng đã khởi chạy được sau khi chọn HEX trong `firmware`. Cần kiểm tra từng chức năng gồm mật khẩu đúng/sai, thời gian sáng đèn hành lang, rèm, chế độ đi vắng, cảm biến nhiệt độ và cảnh báo gas. Mã Slave hiện xuất chuỗi thông báo tới cổng nối tiếp. Chức năng gửi SMS thực tế, cảnh báo nhiệt độ trên 60 °C, điều khiển quạt thứ hai và menu điều khiển thiết bị cần được đối chiếu thêm với mạch và báo cáo.

The firmware contains device logic. Cooling runs after unlocking, with the fan above 35 °C and below 40 °C and air conditioning from 40 °C. The simulation starts with the HEX files in `firmware`; individual features still need verification. Serial messages are implemented. Actual SMS delivery, the over-60 °C alarm, a second fan, and the device-control menu require further review against the circuit and report.
