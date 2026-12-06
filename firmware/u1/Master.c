#include <reg52.h>

#define UART_CMD_UNLOCK 'U'
#define UART_CMD_LOCK 'L'
#define UART_CMD_HOME 'H'
#define UART_CMD_AWAY 'A'
#define UART_CMD_INTRUSION 'W'
#define UART_CMD_CLEAR_INTRUSION 'S'
#define UART_CMD_GAS 'G'
#define UART_CMD_CLEAR_GAS 'N'

// --- 1. KHAI BAO BAN PHIM MA TRAN 4x3 (PORT 1) ---
sbit R1 = P1^0;
sbit R2 = P1^1;
sbit R3 = P1^2;
sbit R4 = P1^3;
sbit C1 = P1^4;
sbit C2 = P1^5;
sbit C3 = P1^6;
sbit MODE_HOME_BTN = P1^7;  // Nut chuyen che do Nha / Di vang

// --- 2. KHAI BAO NUT NHAN & LED CANH BAO (PORT 0) ---
sbit LED_WARN = P0^0;       // Den D4 bao sai mat khau / canh bao
sbit BTN_CUA  = P0^1;       // Nut nhan Mo/Dong Cua
sbit BTN_REM  = P0^2;       // Nut nhan Mo/Dong Rem
sbit BTN_OFF  = P0^3;       // Nut nhan Tat khan cap
sbit DEN_1    = P0^4;       // Den dieu khien theo cam bien anh sang (1: Toi -> Bat, 0: Sang -> Tat)

// --- 3. KHAI BAO LCD2 & CAM BIEN (PORT 2) ---
sbit LCD_RS   = P2^0;
sbit LCD_EN   = P2^1;
sbit PIR_IN   = P2^2;       // Cam bien chuyen dong (1 = co nguoi)
sbit LDR_IN1  = P2^3;       // Cam bien anh sang (1 = sang, 0 = toi)
sbit LCD_D4   = P2^4;
sbit LCD_D5   = P2^5;
sbit LCD_D6   = P2^6;
sbit LCD_D7   = P2^7;

// --- 4. KHAI BAO DONG CO L293D & LED TRANG THAI (PORT 3) ---
sbit M1_IN1   = P3^2;       // Motor Cua - chieu A
sbit M1_IN2   = P3^3;       // Motor Cua - chieu B
sbit M2_IN3   = P3^4;       // Motor Rem - chieu A
sbit M2_IN4   = P3^5;       // Motor Rem - chieu B
sbit LED_D1   = P3^6;       // Den D1 bao he thong da mo khoa
sbit LED_HOME = P3^7;       // Den D3 bao che do O nha (HOME)

// --- BIEN TOAN CUC ---
#define PASSWORD_LENGTH 8

char code PASS_DUNG[PASSWORD_LENGTH + 1] = "12345678"; // Mat khau 8 ky tu
char pass_nhap[PASSWORD_LENGTH + 1];
unsigned char idx = 0;

bit da_mo_khoa   = 0;       // 0: Khoa, 1: Da nhap dung mat khau
bit che_do_home  = 1;       // 1: O nha (HOME), 0: Di vang (AWAY)
bit cua_dang_mo  = 0;
bit rem_dang_mo  = 0;
bit ldr_cu       = 0;
bit pir_da_bao   = 0;
bit gas_khan_cap = 0;

// --- HAM DELAY (THACH ANH 11.0592 MHz) ---
void delay_ms(unsigned int ms) {
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 114; j++);
}

// --- GIAO TIEP UART VOI U2 SLAVE (9600 BPS) ---
void UART_Init(void) {
    TMOD = 0x20;    // Timer 1, che do 2 (8-bit tu nap lai)
    TH1  = 0xFD;    // Baud 9600 bps
    SCON = 0x50;    // Mode 1 (8-bit UART), cho phep nhan tu U2_TX (P3.0)
    TR1  = 1;
}

void UART_SendChar(unsigned char c) {
    SBUF = c;
    while (TI == 0);
    TI = 0;
}

// --- DIEU KHIEN MAN HINH LCD2 (4-BIT) ---
void LCD_Enable(void) {
    LCD_EN = 1;
    delay_ms(1);
    LCD_EN = 0;
    delay_ms(1);
}

void LCD_Send4Bit(unsigned char val) {
    LCD_D4 = val & 0x01;
    LCD_D5 = (val >> 1) & 0x01;
    LCD_D6 = (val >> 2) & 0x01;
    LCD_D7 = (val >> 3) & 0x01;
}

void LCD_Cmd(unsigned char cmd) {
    LCD_RS = 0;
    LCD_Send4Bit(cmd >> 4);
    LCD_Enable();
    LCD_Send4Bit(cmd & 0x0F);
    LCD_Enable();
    if (cmd == 0x01 || cmd == 0x02) delay_ms(2);
}

void LCD_Char(unsigned char dat) {
    LCD_RS = 1;
    LCD_Send4Bit(dat >> 4);
    LCD_Enable();
    LCD_Send4Bit(dat & 0x0F);
    LCD_Enable();
}

void LCD_String(char *s) {
    while (*s) LCD_Char(*s++);
}

void LCD_GotoXY(unsigned char x, unsigned char y) {
    LCD_Cmd((y == 0 ? 0x80 : 0xC0) + x);
}

void LCD_Init(void) {
    delay_ms(20);
    LCD_RS = 0; LCD_EN = 0;
    LCD_Send4Bit(0x03); LCD_Enable();
    LCD_Enable(); LCD_Enable();
    LCD_Send4Bit(0x02); LCD_Enable();
    LCD_Cmd(0x28);  // 4-bit, 2 dong
    LCD_Cmd(0x0C);  // Bat hien thi, tat con tro
    LCD_Cmd(0x06);  // Tu dong dich con tro
    LCD_Cmd(0x01);  // Xoa man hinh
}
void DieuKhien_Rem(unsigned char mo);
// --- DIEU KHIEN DONG CO CUA VA REM (QUA L293D) ---
void DieuKhien_Cua(unsigned char mo) {
    if (mo) {
        M1_IN1 = 1; M1_IN2 = 0; // Quay chieu mo cua
        delay_ms(500);
        M1_IN1 = 0; M1_IN2 = 0; // Dung giu vi tri
        cua_dang_mo = 1;
        // Tu dong mo rem khi mo cua
        if (!rem_dang_mo) {
            DieuKhien_Rem(1);
        }
    } else {
        M1_IN1 = 0; M1_IN2 = 1; // Quay chieu dong cua
        delay_ms(500);
        M1_IN1 = 0; M1_IN2 = 0;
        cua_dang_mo = 0;
    }
}

void DieuKhien_Rem(unsigned char mo) {
    if (mo) {
        M2_IN3 = 1; M2_IN4 = 0; // Quay chieu keo rem mo
        delay_ms(500);
        M2_IN3 = 0; M2_IN4 = 0;
        rem_dang_mo = 1;
    } else {
        M2_IN3 = 0; M2_IN4 = 1; // Quay chieu dong rem
        delay_ms(500);
        M2_IN3 = 0; M2_IN4 = 0;
        rem_dang_mo = 0;
    }
}

// --- QUET BAN PHIM MA TRAN 4x3 ---
char Read_Keypad(void) {
    R1 = 0; R2 = 1; R3 = 1; R4 = 1;
    if (C1 == 0) { delay_ms(20); while (C1 == 0); return '1'; }
    if (C2 == 0) { delay_ms(20); while (C2 == 0); return '2'; }
    if (C3 == 0) { delay_ms(20); while (C3 == 0); return '3'; }

    R1 = 1; R2 = 0; R3 = 1; R4 = 1;
    if (C1 == 0) { delay_ms(20); while (C1 == 0); return '4'; }
    if (C2 == 0) { delay_ms(20); while (C2 == 0); return '5'; }
    if (C3 == 0) { delay_ms(20); while (C3 == 0); return '6'; }

    R1 = 1; R2 = 1; R3 = 0; R4 = 1;
    if (C1 == 0) { delay_ms(20); while (C1 == 0); return '7'; }
    if (C2 == 0) { delay_ms(20); while (C2 == 0); return '8'; }
    if (C3 == 0) { delay_ms(20); while (C3 == 0); return '9'; }

    R1 = 1; R2 = 1; R3 = 1; R4 = 0;
    if (C1 == 0) { delay_ms(20); while (C1 == 0); return '*'; }
    if (C2 == 0) { delay_ms(20); while (C2 == 0); return '0'; }
    if (C3 == 0) { delay_ms(20); while (C3 == 0); return '#'; }

    R1 = 1; R2 = 1; R3 = 1; R4 = 1;
    return 0;
}

void HienThi_ManHinhChinh(void) {
    LCD_Cmd(0x01);
    LCD_GotoXY(0, 0);
    if (!da_mo_khoa) {
        LCD_String("NHAP MAT KHAU:");
        LCD_GotoXY(0, 1);
    } else {
        LCD_String(che_do_home ? "MODE: O NHA" : "MODE: DI VANG");
        LCD_GotoXY(0, 1);
        LCD_String(cua_dang_mo ? "CUA:MO " : "CUA:DONG ");
        LCD_String(rem_dang_mo ? "REM:MO" : "REM:DONG");
    }
}

void Chop_LED_Warn_5Lan(void) {
    unsigned char i;
    for (i = 0; i < 5; i++) {
        LED_WARN = 1; delay_ms(200);
        LED_WARN = 0; delay_ms(200);
    }
}

void main(void) {
    char key;
    unsigned char i, dung;

    // Khoi tao trang thai ban dau
    P0 = 0xFE;          // LED_WARN = 0, cac nut BTN_CUA/REM/OFF = 1
    P1 = 0xFF;
    PIR_IN = 1; LDR_IN1 = 1;
    M1_IN1 = 0; M1_IN2 = 0; M2_IN3 = 0; M2_IN4 = 0;
    LED_D1 = 0;
    LED_HOME = 1;       // Mac dinh che do O nha
    DEN_1 = 0;          // Ban dau chua mo khoa -> tat DEN_1


    UART_Init();
    LCD_Init();
    HienThi_ManHinhChinh();
    UART_SendChar(UART_CMD_HOME); // Dong bo che do HOME voi U2

    while (1) {
        // 1. NHAN PHAN HOI KHAN CAP TU U2 (KHI RO RI KHI GAS)
        if (RI == 1) {
            char rx = SBUF;
            RI = 0;
            if (rx == UART_CMD_GAS) {
                gas_khan_cap = 1;
                pir_da_bao   = 0;
                LED_WARN     = 1;
                if (!cua_dang_mo) DieuKhien_Cua(1);
                if (!rem_dang_mo) DieuKhien_Rem(1);
                LCD_Cmd(0x01);
                LCD_GotoXY(0, 0); LCD_String("CANH BAO KHI GAS");
                LCD_GotoXY(0, 1); LCD_String("DA MO CUA & REM!");
            } else if (rx == UART_CMD_CLEAR_GAS) {
                gas_khan_cap = 0;
                LED_WARN     = 0;
                HienThi_ManHinhChinh();
            }
        }

        // 2. NUT TAT KHAN CAP (BTN_OFF)
        if (BTN_OFF == 0 && !gas_khan_cap) {
            delay_ms(20);
            while (BTN_OFF == 0);
            da_mo_khoa   = 0;
            gas_khan_cap = 0;
            LED_D1       = 0;
            LED_WARN     = 0;
            DEN_1        = 0;
            idx          = 0;
            if (cua_dang_mo) DieuKhien_Cua(0);
            if (rem_dang_mo) DieuKhien_Rem(0);
            UART_SendChar(UART_CMD_LOCK);
            LCD_Cmd(0x01);
            LCD_GotoXY(0, 0); LCD_String("DA KHOA HE THONG");
            delay_ms(1000);
            HienThi_ManHinhChinh();
        }

        // 3. CHUYEN CHE DO O NHA / DI VANG (MODE_HOME)
        if (MODE_HOME_BTN == 0 && !gas_khan_cap) {
            delay_ms(20);
            while (MODE_HOME_BTN == 0);
            che_do_home = !che_do_home;
            LED_HOME = che_do_home;
            pir_da_bao = 0;
            LED_WARN = 0;
            UART_SendChar(che_do_home ? UART_CMD_HOME : UART_CMD_AWAY);

            // Chuyen sang che do DI VANG (che_do_home == 0): tu dong dong cua neu dang mo
            if (!che_do_home && cua_dang_mo) {
                DieuKhien_Cua(0);
            }
            if (rem_dang_mo) {
                DieuKhien_Rem(0);
            }
            HienThi_ManHinhChinh();
        }

        // 4. QUET BAN PHIM NHAP MAT KHAU (KHI CHUA MO KHOA)
        if (!da_mo_khoa && !gas_khan_cap) {
            key = Read_Keypad();
            if (key != 0) {
                if (key == '#') {
                    // Phim '#' de xoa nhap lai tu dau
                    idx = 0;
                    HienThi_ManHinhChinh();
                } else if (idx < PASSWORD_LENGTH) {
                    pass_nhap[idx++] = key;
                    LCD_Char('*');

                    if (idx == PASSWORD_LENGTH) {
                        pass_nhap[PASSWORD_LENGTH] = '\0';
                        delay_ms(250);
                        dung = 1;
                        for (i = 0; i < PASSWORD_LENGTH; i++) {
                            if (pass_nhap[i] != PASS_DUNG[i]) { dung = 0; break; }
                        }

                        if (dung) {
                            da_mo_khoa = 1;
                            LED_D1 = 1;
                            UART_SendChar(UART_CMD_UNLOCK); // Gui lenh mo khoa sang U2
                            LCD_Cmd(0x01);
                            LCD_GotoXY(0, 0); LCD_String("MAT KHAU DUNG!");
                            LCD_GotoXY(0, 1); LCD_String("DANG MO CUA...");
                            DieuKhien_Cua(1);
                            idx = 0;
                            HienThi_ManHinhChinh();
                        } else {
                            LCD_Cmd(0x01);
                            LCD_GotoXY(0, 0); LCD_String("SAI MAT KHAU!");
                            LCD_GotoXY(0, 1); LCD_String("THU LAI...");
                            Chop_LED_Warn_5Lan();
                            idx = 0;
                            HienThi_ManHinhChinh();
                        }
                    }
                }
            }
        }

        // 5. DIEU KHIEN CUA, REM & CAM BIEN KHI HE THONG DA MO KHOA
        if (da_mo_khoa && !gas_khan_cap) {
            // Sau khi mo cua: troi toi (LDR_IN1 == 0) bat DEN_1, troi sang (LDR_IN1 == 1) tat DEN_1
            DEN_1 = (LDR_IN1 == 0) ? 1 : 0;

            // Nut mo/dong Cua thu cong
            if (BTN_CUA == 0) {
                delay_ms(20);
                while (BTN_CUA == 0);
                DieuKhien_Cua(!cua_dang_mo);
                HienThi_ManHinhChinh();
            }

            // Nut mo/dong Rem thu cong
            if (BTN_REM == 0) {
                delay_ms(20);
                while (BTN_REM == 0);
                DieuKhien_Rem(!rem_dang_mo);
                HienThi_ManHinhChinh();
            }

            // Tu dong dong/mo rem theo cam bien anh sang LDR (khi o che do HOME)
            if (che_do_home) {
                if (LDR_IN1 != ldr_cu) {
                    delay_ms(50);
                    ldr_cu = LDR_IN1;
                    if (ldr_cu == 1 && !rem_dang_mo) {
                        DieuKhien_Rem(1); // Troi sang -> Mo rem
                        HienThi_ManHinhChinh();
                    } else if (ldr_cu == 0 && rem_dang_mo) {
                        DieuKhien_Rem(0); // Troi toi -> Dong rem
                        HienThi_ManHinhChinh();
                    }
                }
            }
        }

        // 6. GIAM SAT CHONG TROM (PIR_IN) KHI O CHE DO DI VANG (AWAY)
        if (!che_do_home && !gas_khan_cap) {
            if (PIR_IN == 1 && !pir_da_bao) {
                pir_da_bao = 1;
                LED_WARN = 1;
                UART_SendChar(UART_CMD_INTRUSION); // Gui canh bao xam nhap sang U2 hu coi + bao GSM
                LCD_Cmd(0x01);
                LCD_GotoXY(0, 0); LCD_String("CANH BAO TROM!");
                LCD_GotoXY(0, 1); LCD_String("CO CHUYEN DONG!");
            } else if (PIR_IN == 0 && pir_da_bao) {
                pir_da_bao = 0;
                LED_WARN = 0;
                UART_SendChar(UART_CMD_CLEAR_INTRUSION); // Gui lenh tat coi sang U2 khi het chuyen dong
                HienThi_ManHinhChinh();
            }
        }
    }
}
