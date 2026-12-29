# Đề tài: Thiết kế IP `pulsegen_ip` phát chuỗi N xung với độ rộng và khoảng cách cấu hình

Báo cáo và mã nguồn đồ án môn **Thiết kế hệ thống nhúng** — Học viện Kỹ thuật Mật mã (Khoa Điện tử - Vi mạch).

- **Sinh viên thực hiện:** Hoàng Trung Hiếu — MSSV: `DT070217` — Lớp: `L02`
- **Giảng viên hướng dẫn:** ThS. Nguyễn Thanh Ngọc
- **Kit phần cứng:** Digilent Arty A7-35T (`xc7a35ticsg324-1L`)
- **Công cụ:** Xilinx Vivado 2022.2 & Vitis 2022.2
- **Ngôn ngữ:** VHDL (RTL IP), SystemVerilog (Testbench), C (MicroBlaze Bare-metal)

---

## 1. Cấu trúc thư mục

```text
.
├── README.md
├── pulsegen_ip/                 # Custom IP AXI4-Lite Slave
├── tb_pulsegen.sv               # Testbench mô phỏng
├── arty_a7_35t.xdc               # File ràng buộc chân vật lý
├── design_1_wrapper.xsa          # File xuất phần cứng dùng cho Vitis
├── main.c                        # Ứng dụng C chạy trên MicroBlaze
└── images/
    ├── block design.png
    ├── Waveform.png
    ├── vitis.png
    ├── Utilization.png
    └── Timing.png
```

---

## 2. Bản đồ 6 thanh ghi AXI4-Lite (`Base Address: 0x44A00000`)

| **Offset** | **Tên thanh ghi** | **Quyền** | **Mô tả** |
|---|---|---|---|
| `0x00` | `CTRL` | R/W | Bit 0: `START`, bit 1: `STOP/CLEAR` |
| `0x04` | `STATUS` | R | Bit 0: `BUSY`, bit 1: `DONE` |
| `0x08` | `PULSE_WIDTH` | R/W | Độ rộng xung mức cao |
| `0x0C` | `PULSE_GAP` | R/W | Khoảng cách giữa hai xung |
| `0x10` | `NUM_PULSES` | R/W | Số lượng xung cần phát N |
| `0x14` | `CNT_OUT` | R | Số xung đã phát hoàn tất |

---

## 3. Sơ đồ kết nối và cấu hình trên kit Arty A7-35T

### Kiến trúc hệ thống

Hệ thống sử dụng MicroBlaze làm bộ xử lý trung tâm, giao tiếp với IP `pulsegen_ip` thông qua chuẩn AXI4-Lite.

Các thành phần chính:

- `clk_wiz_1`: Tạo clock hệ thống 100 MHz.
- `rst_clk_wiz_1_100M`: Tạo và phân phối tín hiệu reset.
- `microblaze_0`: Chạy chương trình điều khiển.
- `local_memory`: Lưu trữ chương trình và dữ liệu.
- `mdm_1`: Hỗ trợ debug qua JTAG.
- `AXI Interconnect`: Kết nối MicroBlaze với các ngoại vi.
- `axi_uartlite_0`: Giao tiếp UART với máy tính.
- `pulsegen_ip_0`: Phát chuỗi xung ra cổng `s00_pulse_out_0`.

### Gán chân XDC

| **Tín hiệu** | **Chân FPGA** | **Chức năng** |
|---|---|---|
| `clk_in1_0` | `E3` | Clock đầu vào 100 MHz |
| `s00_pulse_out_0` | `H5` | Tín hiệu đầu ra chuỗi xung |

Chuẩn điện áp sử dụng: `LVCMOS33`.

### Điều khiển bằng chương trình Vitis

- Chương trình C chạy trên MicroBlaze.
- Ghi cấu hình độ rộng xung, khoảng cách và số lượng xung vào các thanh ghi.
- Gửi lệnh START để khởi động IP.
- Đọc STATUS để kiểm tra BUSY và DONE.
- Đọc CNT_OUT để kiểm tra số lượng xung đã phát.

---

## 4. Kết quả mô phỏng và thực nghiệm

### Sơ đồ Block Design

[Block Design](images/block%20design.png) ([image](images/block%20design.png))

### Mô phỏng XSim (`tb_pulsegen.sv`)

[Waveform](images/Waveform.png) ([image](images/Waveform.png))

Testbench mô phỏng ba kịch bản phát xung với các thông số độ rộng xung, khoảng cách và số lượng xung khác nhau.

| **Đợt** | **WIDTH** | **GAP** | **N** | **CNT_OUT kỳ vọng** |
|---|---:|---:|---:|---:|
| 1 | 2500 | 2500 | 5 | 5 |
| 2 | 1000 | 4000 | 10 | 10 |
| 3 | 4000 | 1500 | 7 | 7 |

Lưu ý: Testbench sử dụng mô hình phát xung riêng, chưa gọi trực tiếp lõi `pulsegen_core_new`, do đó chưa kiểm chứng trực tiếp RTL của IP.

### Kết quả chạy trên Vitis Serial Terminal

[Vitis](images/vitis.png) ([image](images/vitis.png))

- Giao tiếp UART: `9600 baud`.
- Chương trình C điều khiển IP thông qua các thanh ghi AXI4-Lite.
- Kiểm tra trạng thái BUSY, DONE và số xung CNT_OUT.

### Ba cấu hình thử nghiệm trên kit

| **Đợt** | **TW** | **TG** | **N** | **T tính toán** | **CNT_OUT** |
|---|---:|---:|---:|---:|---:|
| 1 | 25 ms | 25 ms | 5 | 225 ms | 5 |
| 2 | 10 ms | 40 ms | 10 | 460 ms | 10 |
| 3 | 40 ms | 15 ms | 7 | 370 ms | 7 |

Nhận xét: Cả ba đợt đều phát đủ số lượng xung. Khi đang phát `BUSY = 1`, khi hoàn thành `BUSY = 0` và `DONE = 1`. Giá trị CNT_OUT đọc được khớp với số xung cấu hình.

Thời gian trong bảng là giá trị tính toán, chưa phải kết quả đo trực tiếp bằng máy hiện sóng.

### Báo cáo tài nguyên & Định thời (Vivado Implementation)

[Utilization](images/Utilization.png) ([image](images/Utilization.png))

[Timing Summary](images/Timing.png) ([image](images/Timing.png))

Kết quả sử dụng tài nguyên của toàn hệ thống:

| **Tài nguyên** | **Đã sử dụng** | **Tổng** | **Tỷ lệ** |
|---|---:|---:|---:|
| LUT | 1654 | 20800 | 7,95% |
| Flip-Flop | 1647 | 41600 | 3,96% |
| Block RAM | 16 | 50 | 32% |
| IO | 5 | 210 | 2,38% |
| MMCM | 1 | 5 | 20% |

Kết quả phân tích định thời:

| **Thông số** | **Kết quả** |
|---|---:|
| WNS | 1,894 ns |
| TNS | 0,000 ns |
| WHS | 0,047 ns |
| THS | 0,000 ns |
| WPWS | 3,000 ns |
| TPWS | 0,000 ns |

---

## 5. Báo cáo và Video Demo

- **Báo cáo PDF:** Báo cáo môn học Thiết kế hệ thống nhúng – Thiết kế IP `pulsegen_ip`.
- **Mã nguồn VHDL:** Lõi phát xung và module giao tiếp AXI4-Lite.
- **Testbench:** `tb_pulsegen.sv`.
- **Chương trình Vitis:** `main.c`.
- **Ảnh minh chứng:** Thư mục `images/`.

### Tài liệu tham khảo

1. Digilent Inc., Arty A7 Reference Manual.
2. Xilinx Inc., MicroBlaze Processor Reference Guide, UG984.
3. Xilinx Inc., Vivado Design Suite: AXI Reference Guide, UG1037.
