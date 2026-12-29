# Đề tài: Thiết kế IP `pulsegen_ip` phát chuỗi N xung với độ rộng và khoảng cách cấu hình

**Học phần:** Thiết kế hệ thống nhúng  
**Sinh viên thực hiện:** Hoàng Trung Hiếu  
**MSSV:** DT070217  
**Lớp:** L02  
**Giảng viên hướng dẫn:** ThS. Nguyễn Thanh Ngọc

## 1. Cấu trúc thư mục

```text
.
├── README.md
├── pulsegen_ip/
│   ├── hdl/
│   │   ├── pulsegen_ip_v1_0.v
│   │   ├── pulsegen_ip_v1_0_S00_AXI.v
│   │   └── pulsegen_core_new.vhd
│   └── ...
├── tb_pulsegen.sv
├── arty_a7_35t.xdc
├── main.c
└── Hình ảnh/
    ├── block design.png
    ├── Waveform.png
    ├── vitis.png
    ├── Utilization.png
    └── Timing.png
```

## 2. Giới thiệu IP `pulsegen_ip`

IP `pulsegen_ip` được thiết kế để tạo chuỗi N xung với độ rộng xung mức cao và khoảng cách giữa các xung có thể cấu hình thông qua giao tiếp AXI4-Lite.

- **Board:** Arty A7-35T.
- **Clock:** 100 MHz.
- **Chu kỳ clock:** 10 ns.
- **Công cụ thiết kế:** Vivado 2022.2 và Vitis 2022.2.
- **Ngôn ngữ:** VHDL, SystemVerilog và C.
- **Giao tiếp:** AXI4-Lite.
- **Địa chỉ cơ sở IP:** `0x44A00000`.

### Các thanh ghi AXI4-Lite

| Offset | Tên thanh ghi | Chức năng |
|---|---|---|
| `0x00` | CTRL | Điều khiển START và STOP/CLEAR |
| `0x04` | STATUS | Đọc trạng thái BUSY và DONE |
| `0x08` | PULSE_WIDTH | Cấu hình độ rộng xung mức cao |
| `0x0C` | PULSE_GAP | Cấu hình khoảng cách giữa các xung |
| `0x10` | NUM_PULSES | Cấu hình số lượng xung N |
| `0x14` | CNT_OUT | Đọc số lượng xung đã phát |

### Nguyên lý hoạt động

IP sử dụng máy trạng thái FSM gồm bốn trạng thái:

- `S_IDLE`: Chờ lệnh bắt đầu.
- `S_HIGH`: Phát xung mức cao.
- `S_GAP`: Tạo khoảng nghỉ giữa hai xung.
- `S_DONE`: Báo hoàn thành chuỗi xung.

MicroBlaze ghi các thông số cấu hình vào thanh ghi AXI4-Lite. Sau khi nhận lệnh START, IP bắt đầu phát chuỗi xung theo các thông số đã thiết lập.

## 3. Thiết kế hệ thống và cấu hình phần cứng

### Sơ đồ Block Design

![Block Design](H%C3%ACnh%20%E1%BA%A3nh/block%20design.png)

Hệ thống được xây dựng trên Vivado với các thành phần chính:

- MicroBlaze: Bộ xử lý mềm điều khiển hệ thống.
- Local Memory: Bộ nhớ chương trình và dữ liệu.
- AXI Interconnect: Kết nối các thiết bị ngoại vi.
- AXI UARTLite: Giao tiếp UART với máy tính.
- `pulsegen_ip_0`: IP phát chuỗi xung.
- Clock Wizard và Processor System Reset: Cung cấp và điều khiển tín hiệu clock, reset.

### Cấu hình chân XDC

| Tín hiệu | Chân FPGA | I/O Standard |
|---|---|---|
| `clk_in1_0` | E3 | LVCMOS33 |
| `s00_pulse_out_0` | H5 | LVCMOS33 |

Clock đầu vào được cấu hình với chu kỳ 10 ns, tương ứng tần số 100 MHz.

### Chương trình điều khiển trên Vitis

Chương trình C chạy trên MicroBlaze thực hiện các công việc:

1. Xóa trạng thái và bộ đếm cũ.
2. Ghi các thông số WIDTH, GAP và N vào thanh ghi.
3. Đọc lại giá trị cấu hình.
4. Gửi lệnh START.
5. Kiểm tra thanh ghi STATUS cho đến khi IP hoàn thành.
6. Đọc số lượng xung đã phát từ CNT_OUT.

Giao tiếp UART được cấu hình ở tốc độ `9600 baud`.

## 4. Kết quả mô phỏng và thực nghiệm

### Mô phỏng XSim (`tb_pulsegen.sv`)

![Waveform](H%C3%ACnh%20%E1%BA%A3nh/Waveform.png)

Testbench mô phỏng ba kịch bản phát xung với các thông số độ rộng xung, khoảng cách và số lượng xung khác nhau.

| Đợt | WIDTH | GAP | N | CNT_OUT kỳ vọng |
|---|---:|---:|---:|---:|
| 1 | 2500 | 2500 | 5 | 5 |
| 2 | 1000 | 4000 | 10 | 10 |
| 3 | 4000 | 1500 | 7 | 7 |

**Lưu ý:** Testbench sử dụng mô hình phát xung riêng, chưa gọi trực tiếp lõi `pulsegen_core_new`, do đó chưa kiểm chứng trực tiếp RTL của IP.

### Kết quả chạy trên Vitis Serial Terminal

![Vitis](H%C3%ACnh%20%E1%BA%A3nh/vitis.png)

- Giao tiếp UART: `9600 baud`.
- Chương trình C điều khiển IP thông qua các thanh ghi AXI4-Lite.
- Cấu hình thông số WIDTH, GAP và N.
- Đọc trạng thái BUSY, DONE và số lượng xung CNT_OUT.

### Kết quả thử nghiệm

| Đợt | Độ rộng xung (TW) | Khoảng cách (TG) | Số xung (N) | Thời gian dự kiến |
|---|---:|---:|---:|---:|
| 1 | 25 ms | 25 ms | 5 | 225 ms |
| 2 | 10 ms | 40 ms | 10 | 460 ms |
| 3 | 40 ms | 15 ms | 7 | 370 ms |

Kết quả ghi nhận:

- IP phát đủ số lượng xung theo cấu hình.
- BUSY bằng 1 trong quá trình phát xung.
- Khi hoàn thành, BUSY bằng 0 và DONE bằng 1.
- Giá trị CNT_OUT tương ứng với số lượng xung đã cấu hình.

### Kết quả tổng hợp tài nguyên (Utilization)

![Utilization](H%C3%ACnh%20%E1%BA%A3nh/Utilization.png)

### Kết quả phân tích Timing

![Timing](H%C3%ACnh%20%E1%BA%A3nh/Timing.png)

Kết quả phân tích Timing:

- WNS: 1.894 ns.
- TNS: 0 ns.
- WHS: 0.047 ns.
- THS: 0 ns.
- WPWS: 3.000 ns.
- TPWS: 0 ns.

Không ghi nhận vi phạm Timing trong kết quả tổng hợp được báo cáo.

## 5. Báo cáo và video demo

- **Báo cáo:** Trình bày quá trình thiết kế IP, cấu trúc thanh ghi AXI4-Lite, nguyên lý hoạt động, mô phỏng và kết quả thực nghiệm.
- **Video demo:** Trình bày hệ thống trên Arty A7-35T, thao tác cấu hình trên Vitis và kết quả phát chuỗi xung.

