/*===========================================================================
 *  THƯ VIỆN LẬP TRÌNH PIC16F887
 *  Tên: Nguyen Tai Anh Tuan
 *===========================================================================*/

#include <16f887.h>

/*---------------------------------------------------------------------------
 *  CẤU HÌNH ADC 10 BIT
 *---------------------------------------------------------------------------*/
#device adc = 10

/*---------------------------------------------------------------------------
 *  CẤU HÌNH DAO ĐỘNG
 *  Chọn một trong hai cấu hình dưới đây:
 *---------------------------------------------------------------------------*/

// Option 1: Dao động ngoài (External Oscillator)
#fuses hs
#use delay(clock=20m)

// Option 2: Dao động nội (Internal Oscillator)
// #fuses intrc_io
// #use delay(clock=8m)

/*---------------------------------------------------------------------------
 *  CẤU HÌNH LCD (Phải khai báo trước khi include thư viện LCD)
 *---------------------------------------------------------------------------*/
#define LCD_RS         pin_e0      // Chân RS của LCD
#define LCD_RW         pin_e1      // Chân RW của LCD
#define LCD_E          pin_e2      // Chân E của LCD
#define output_lcd     output_d    // Port D điều khiển LCD

#define hang0          0x80        // Hàng 0 LCD
#define hang1          0xc0        // Hàng 1 LCD
#define hang2          0x94        // Hàng 2 LCD
#define hang3          0xd4        // Hàng 3 LCD

#include <tv_lcd.c>

/*---------------------------------------------------------------------------
 *  ĐỊNH NGHĨA CÁC NÚT NHẤN
 *---------------------------------------------------------------------------*/
#define up             pin_E0
#define dw             pin_E1
#define STOP           pin_E2      // Cần thay đổi theo mạch
#define INV            pin_A0      // Cần thay đổi theo mạch
#define NEXT           pin_A1      // Cần thay đổi theo mạch
#define BACK           pin_A2      // Cần thay đổi theo mạch

/*---------------------------------------------------------------------------
 *  CẤU HÌNH GIAO TIẾP UART
 *---------------------------------------------------------------------------*/
#use RS232(baud=9600, xmit=pin_c6, rcv=pin_c7)

/*---------------------------------------------------------------------------
 *  KHAI BÁO BIẾN TOÀN CỤC
 *---------------------------------------------------------------------------*/

// Biến hiển thị
unsigned char tam;
unsigned int8 donvi, chuc, tram;

// Biến điều khiển
unsigned int8 heso, gioi_han_dem;
unsigned int8 i, j, k;
unsigned int8 t0, t1, solan = 100;
unsigned int8 nhan, cap_dong_co = 0;

// Biến PWM và ADC
unsigned int16 duty = 0;
unsigned int16 spl = 0;
unsigned int16 nhiet_do, bdn = 0;

// Biến trạng thái
int1 TT_D;
int1 tt = 0;
int1 chieu = 0;

// Biến đếm ngắt
unsigned int16 n0 = 0, n1 = 0, n2 = 0;

// Mảng hằng số
const unsigned char hang_3[] = {"VXL THAT DE - KY NAY CHAC CHAN QUA MON"};
const unsigned char he_so[] = {1, 2, 4, 8};
const unsigned char gioi_han_dem[] = {50, 100, 150, 200};
const unsigned char ma7doan[] = {0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8, 0x80, 0x90};

/*===========================================================================
 *  CÁC HÀM PHỤC VỤ NGẮT
 *===========================================================================*/

#int_timer0
void ngat_timer0() {
   set_timer0(3);
   n0++;
}

#int_timer1
void ngat_timer1() {
   set_timer1(3036);
   n1++;
}

#int_timer2
void ngat_timer2() {
   set_timer2(3);
   n2++;
}

#int_rda
void nhan_uart() {
   unsigned char nhan_nhiet_do0 = getc();
   unsigned char nhan_nhiet_do1 = getc();
}

#int_ad
void ngat_adc() {
   unsigned int16 an[8];
   an[tt] = read_adc(adc_read_only) * 0.489;
}

/*===========================================================================
 *  CÁC HÀM GIẢI MÃ VÀ HIỂN THỊ
 *===========================================================================*/

/*---------------------------------------------------------------------------
 *  Giải mã LED 7 đoạn
 *  Input: Số cần hiển thị (0-999)
 *  Output: tram, chuc, donvi đã được mã hóa
 *---------------------------------------------------------------------------*/
void giai_ma_7_doan(unsigned int16 so) {
   tram = ma7doan[so / 100];
   chuc = ma7doan[so / 10 % 10];
   donvi = ma7doan[so % 10];
   
   // Xóa số 0 vô nghĩa
   if (tram == 0xC0) {
      tram = 0xFF;
      if (chuc == 0xC0) {
         chuc = 0xFF;
      }
   }
}

/*---------------------------------------------------------------------------
 *  Hiển thị LED 7 đoạn (không quét)
 *---------------------------------------------------------------------------*/
void hien_thi_7_doan() {
   output_d(donvi);
   output_c(chuc);
   output_b(tram);
}

/*---------------------------------------------------------------------------
 *  Hiển thị LED 7 đoạn (quét)
 *  Sử dụng kỹ thuật quét để tiết kiệm chân I/O
 *---------------------------------------------------------------------------*/
void hien_thi_7_doan_quet(unsigned int16 so) {
   // Hiển thị hàng trăm
   output_d(ma7doan[so / 100 % 10]);
   output_low(pin_a0);
   delay_ms(1);
   output_high(pin_a0);
   
   // Hiển thị hàng chục
   output_d(ma7doan[so / 10 % 10]);
   output_low(pin_a1);
   delay_ms(1);
   output_high(pin_a1);
   
   // Hiển thị hàng đơn vị
   output_d(ma7doan[so % 10]);
   output_low(pin_a2);
   delay_ms(1);
   output_high(pin_a2);
}

/*---------------------------------------------------------------------------
 *  Giải mã LCD
 *  Chuyển đổi số thành ký tự ASCII để hiển thị
 *---------------------------------------------------------------------------*/
void giai_ma_LCD(unsigned int16 so) {
   tram = so / 100 + 0x30;
   chuc = so / 10 % 10 + 0x30;
   donvi = so % 10 + 0x30;
   
   // Thay số 0 vô nghĩa bằng khoảng trắng
   if (tram == 0x30) {
      tram = 0x20;
      if (chuc == 0x30) {
         chuc = 0x20;
      }
   }
}

/*---------------------------------------------------------------------------
 *  Hiển thị LCD
 *---------------------------------------------------------------------------*/
void hien_thi_LCD(unsigned int8 san_pham0) {
   lcd_command(hang0);
   lcd_data("NGUYEN TAI ANH TUAN");
   
   lcd_command(hang1);
   printf(lcd_data, "SAN PHAM: %02u CAI", san_pham0);
}

/*===========================================================================
 *  CÁC HÀM XỬ LÝ NÚT NHẤN
 *===========================================================================*/

/*---------------------------------------------------------------------------
 *  Xử lý nút NEXT và BACK (chuyển menu)
 *---------------------------------------------------------------------------*/
void nut_nhan_menu() {
   // Xử lý nút NEXT
   if (input(NEXT) == 0) {
      delay_ms(20);  // Chống dội
      if (input(NEXT) == 0) {
         tt++;
         if (tt > 5) tt = 0;
         while (input(NEXT) == 0);  // Chờ nhả phím
      }
   }
   
   // Xử lý nút BACK
   if (input(BACK) == 0) {
      delay_ms(20);  // Chống dội
      if (input(BACK) == 0) {
         tt--;
         if (tt < 0) tt = 5;
         while (input(BACK) == 0);  // Chờ nhả phím
      }
   }
}

/*---------------------------------------------------------------------------
 *  Đếm sản phẩm bằng nút nhấn
 *---------------------------------------------------------------------------*/
void phim_nhan_dem_san_pham(unsigned int8 *sp, unsigned int8 pin_sp) {
   if (!input(pin_sp)) {
      delay_ms(20);  // Chống dội
      if (!input(pin_sp)) {
         (*sp)++;
         if (*sp == 100) *sp = 0;
         while (!input(pin_sp));  // Chờ nhả phím
      }
   }
}

/*---------------------------------------------------------------------------
 *  Điều khiển động cơ 10 cấp độ bằng UP/DW/INV
 *---------------------------------------------------------------------------*/
void dieu_khien_dong_co_10_cap() {
   // Nút UP: Tăng duty cycle
   if (input(up) == 0) {
      delay_ms(20);
      if (input(up) == 0) {
         if (duty < 1000) duty += 100;
         while (input(up) == 0);
      }
   }
   
   // Nút DOWN: Giảm duty cycle
   if (input(dw) == 0) {
      delay_ms(20);
      if (input(dw) == 0) {
         if (duty > 0) duty -= 100;
         while (input(dw) == 0);
      }
   }
   
   // Nút INV: Đảo chiều
   if (input(INV) == 0) {
      delay_ms(20);
      if (input(INV) == 0) {
         chieu = !chieu;
         while (input(INV) == 0);
      }
   }
   
   // Điều khiển chiều quay
   if (chieu == 0) {
      set_pwm1_duty(duty);
      set_pwm2_duty(0);
   } else {
      set_pwm1_duty(0);
      set_pwm2_duty(duty);
   }
}

/*===========================================================================
 *  CÁC HÀM XỬ LÝ ADC VÀ CẢM BIẾN
 *===========================================================================*/

/*---------------------------------------------------------------------------
 *  Đọc nhiệt độ từ cảm biến LM35
 *  Input: kenh - Kênh ADC (0-7)
 *  Output: nhiet_do - Nhiệt độ đo được (°C)
 *---------------------------------------------------------------------------*/
void doc_nhiet_do_LM35(unsigned int8 kenh) {
   set_adc_channel(kenh);
   delay_ms(1);
   
   nhiet_do = 0;
   for (k = 0; k < solan; k++) {
      nhiet_do += read_adc();
      delay_us(10);
   }
   nhiet_do = nhiet_do / solan / 2.046;
}

/*===========================================================================
 *  CÁC HÀM XỬ LÝ TIMER VÀ COUNTER
 *===========================================================================*/

/*---------------------------------------------------------------------------
 *  Đếm sản phẩm bằng Counter 0
 *---------------------------------------------------------------------------*/
void dem_san_pham_counter0() {
   // Đếm từ 0 -> 25
   t0 = get_timer0();
   if (t0 >= 25) {
      set_timer0(t0 - 24);
   }
   
   // Hoặc đếm từ 25 -> 0
   // t0 = 24 - get_timer0();
   // if (t0 < 0) set_timer0(0);
   
   lcd_command(hang1);
   printf(lcd_data, "DEM SAN PHAM: %d  ", t0);
   
   giai_ma_7_doan(t0);
   hien_thi_7_doan();
}

/*---------------------------------------------------------------------------
 *  Xử lý hệ số chia Timer 1 (1/2/4/8)
 *---------------------------------------------------------------------------*/
void xu_ly_he_so_chia() {
   if (TT_D) {
      switch (heso) {
         case 1:
            setup_timer_1(t1_external | t1_div_by_1);
            break;
         case 2:
            setup_timer_1(t1_external | t1_div_by_2);
            break;
         case 4:
            setup_timer_1(t1_external | t1_div_by_4);
            break;
         case 8:
            setup_timer_1(t1_external | t1_div_by_8);
            break;
         default:
            break;
      }
   }
}

/*---------------------------------------------------------------------------
 *  Xử lý công tắc
 *---------------------------------------------------------------------------*/
void xu_ly_cong_tac(unsigned int8 pin_cong_tac) {
   if (!input(pin_cong_tac)) {
      // Công tắc BẬT - Thực hiện công việc
      output_high(pin_b0);
   } else {
      // Công tắc TẮT - Thực hiện công việc
      output_low(pin_b0);
   }
}

/*===========================================================================
 *  CHƯƠNG TRÌNH CHÍNH
 *===========================================================================*/
void main() {
   
   /*------------------------------------------------------------------------
    *  THIẾT LẬP NGÕ VÀO/RA
    *------------------------------------------------------------------------*/
   set_tris_a(0xFF);    // Port A: Ngõ vào (ADC, nút nhấn)
   set_tris_b(0x00);    // Port B: Ngõ ra
   set_tris_c(0x00);    // Port C: Ngõ ra
   set_tris_d(0x00);    // Port D: Ngõ ra (LCD D0-D7)
   set_tris_e(0xFF);    // Port E: Ngõ vào (nút nhấn)
   
   /*------------------------------------------------------------------------
    *  KHỞI TẠO LCD
    *------------------------------------------------------------------------*/
   lcd_setup();
   lcd_command(hang0);
   lcd_data("NGUYEN TAI ANH TUAN");
   lcd_command(hang1);
   lcd_data("INITIALIZING...");
   delay_ms(1000);
   
   /*------------------------------------------------------------------------
    *  KHỞI TẠO ADC
    *------------------------------------------------------------------------*/
   setup_adc(adc_clock_div_32);
   setup_adc_ports(san0 | san1 | san2 | san3 | san8 | san9 | vss_vdd);
   
   /*------------------------------------------------------------------------
    *  KHỞI TẠO TIMER & COUNTER
    *------------------------------------------------------------------------*/
   
   // Timer 0 (Internal)
   setup_timer_0(t0_internal | t0_div_256);
   set_timer0(3);
   
   // Counter 0 (External) - Đếm sản phẩm
   // setup_timer_0(t0_EXT_H_TO_L | t0_DIV_1);
   // set_timer0(0);
   
   // Timer 1 - Đồng hồ thời gian thực
   setup_timer_1(t1_internal | t1_div_by_8);
   set_timer1(3036);
   
   // Timer 2
   setup_timer_2(t2_div_by_16, 254, 16);
   set_timer2(3);
   
   /*------------------------------------------------------------------------
    *  KHỞI TẠO PWM
    *------------------------------------------------------------------------*/
   setup_ccp1(ccp_pwm);    // PWM kênh 1
   setup_ccp2(ccp_pwm);    // PWM kênh 2
   setup_timer_2(t2_div_by_16, 249, 1);
   set_pwm1_duty(0);       // Dừng động cơ
   set_pwm2_duty(0);       // Dừng động cơ
   
   /*------------------------------------------------------------------------
    *  CHO PHÉP NGẮT
    *------------------------------------------------------------------------*/
   enable_interrupts(int_timer0);
   enable_interrupts(int_timer1);
   enable_interrupts(int_timer2);
   enable_interrupts(int_ad);
   enable_interrupts(global);
   
   /*------------------------------------------------------------------------
    *  VÒNG LẶP CHÍNH
    *------------------------------------------------------------------------*/
   while (TRUE) {
      // Xử lý hiển thị
      giai_ma_7_doan(nhiet_do);
      hien_thi_7_doan();
      
      // Xử lý nút nhấn
      nut_nhan_menu();
      
      // Xử lý ADC
      doc_nhiet_do_LM35(0);
      
      // Xử lý LCD
      hien_thi_LCD(0);
      
      // Xử lý động cơ
      dieu_khien_dong_co_10_cap();
      
      delay_ms(10);
   }
}

/*===========================================================================
 *  KẾT THÚC CHƯƠNG TRÌNH
 *===========================================================================*/