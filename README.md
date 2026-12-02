# Hệ thống nhúng nhà thông minh.

[Mô phỏng Proteus](./SmartHome_Nhom_1_HTN.pdsprj)  |  [Báo cáo đồ án](./docs/smart-home-docs.docx)

## Từ cửa ra vào đến phòng khách

Khi chủ nhà nhập đúng mật khẩu, cửa chính mở, màn hình ở cửa hiện lời chào và đèn hành lang sáng trong 5 giây. Đó là một trong những tình huống nhóm mô phỏng trong đồ án môn Hệ thống nhúng. Thiết kế dùng hai vi điều khiển AT89C52 để kết nối bàn phím, màn hình và các cảm biến với thiết bị trong nhà.

| Tình huống | Phản hồi của ngôi nhà |
| --- | --- |
| Về đến cửa | Mật khẩu đúng sẽ mở cửa. Nếu nhập sai, cửa vẫn khóa, loa phát âm báo và đèn cảnh báo nhấp nháy. |
| Sinh hoạt trong phòng | Đèn bật khi phát hiện chuyển động và tắt sau một lúc phòng vắng. Khi có người ở nhà, rèm mở lúc trời sáng và đóng khi trời tối. |
| Phòng nóng dần | Trên 35 °C, quạt thứ nhất chạy. Từ 38 °C, cả hai quạt chạy. Từ 40 °C, máy lạnh bật và hai quạt tắt. Có thể xem nhiệt độ tại cửa hoặc trong phòng khách. |
| Muốn tự điều khiển | Người dùng có thể dùng nút riêng hoặc chọn thiết bị trên màn hình ở cửa để bật đèn, tắt quạt hay đóng mở cửa. Màn hình cập nhật trạng thái sau mỗi thao tác. |
| Rời nhà | Chế độ **Đi vắng** tắt đèn sinh hoạt. Nếu phát hiện chuyển động, hệ thống hú còi, nháy đèn và gửi tin nhắn cho chủ nhà. |
| Có rò rỉ khí đốt hoặc quá nhiệt | Khi cảm biến báo rò rỉ khí đốt hoặc nhiệt độ vượt 60 °C, hệ thống kích hoạt thông gió, còi, đèn cảnh báo và tin nhắn. |

## Luồng điều khiển

~~~mermaid
flowchart LR
    A["Bàn phím và nút nhấn"] --> U1["AT89C52 · U1"]
    U1 <-->|UART| U2["AT89C52 · U2"]
    U1 --> B["LCD, cửa, rèm và đèn"]
    C["Nhiệt độ và khí đốt"] --> U2
    U2 --> D["Làm mát và cảnh báo"]
~~~

Hai bộ điều khiển trao đổi lệnh và trạng thái qua UART. Ví dụ, khi chủ nhà chọn bật quạt ở cửa, U1 gửi lệnh cho U2. U2 điều khiển quạt và gửi trạng thái về để U1 cập nhật màn hình.

## Phân công hai vi điều khiển

Nhóm chia các chức năng của ngôi nhà cho hai vi điều khiển theo báo cáo chính. Mỗi thư mục bên dưới chứa mã C cho một vi điều khiển và thư mục `build/` chứa tệp HEX để nạp cho vi điều khiển đó trong Proteus.

| Mã nguồn | Chức năng theo thiết kế |
| --- | --- |
| [U1](./firmware/u1/main.c) | Nhận mật khẩu và thao tác nút nhấn, hiển thị lời chào và trình đơn trên LCD, điều khiển cửa, rèm và đèn. Khi mở cửa đúng mật khẩu, đèn hành lang sáng 5 giây. |
| [U2](./firmware/u2/main.c) | Đọc nhiệt độ và khí đốt, hiển thị nhiệt độ trên LED 7 đoạn, điều khiển quạt và máy lạnh, gửi tin nhắn cảnh báo. |

**Khi vẽ mạch:** Tài liệu bổ sung giao đèn và rèm cho U2. Nhóm chọn cách phân công trong báo cáo chính, vì vậy các chân điều khiển đèn và rèm thuộc U1.

**Tiến độ** — Đã biên dịch được cả hai tệp HEX. Hai chương trình hiện chỉ chạy vòng lặp chờ. Các chức năng trong bảng còn cần được lập trình và thử trên Proteus.

## Khởi động dự án

1. Mở [mạch Proteus](./SmartHome_Nhom_1_HTN.pdsprj). Vẽ khối nguồn, mạch đặt lại và thạch anh cho hai AT89C52 trước. Đặt xung nhịp của mỗi vi điều khiển là **11,0592 MHz** theo báo cáo. Với UART, nối TXD (P3.1) của mỗi vi điều khiển sang RXD (P3.0) của vi điều khiển kia và dùng chung GND.
2. Ghi lại các chân đã nối cho từng ngoại vi. Có thể vẽ và thử từng khối, chẳng hạn bàn phím và LCD trên U1, rồi cảm biến nhiệt độ trên U2.
3. Mở [dự án Keil C51](./firmware/SmartHome.uvproj) trong µVision. Chọn cấu hình **U1** để biên dịch [chương trình U1](./firmware/u1/main.c), rồi chọn **U2** để biên dịch [chương trình U2](./firmware/u2/main.c). Nhấn **F7** sau mỗi lần chọn.
4. Trong Proteus, mở thuộc tính từng vi điều khiển và chọn tệp chương trình tương ứng trong mục **Program File**: `firmware/u1/build/u1.hex` cho U1, `firmware/u2/build/u2.hex` cho U2. Hai chương trình ban đầu chỉ chạy vòng lặp chờ. Bổ sung xử lý ngoại vi sau khi chốt chân của từng khối.
