#include <reg52.h>

#define UART_CMD_UNLOCK 'U'
#define UART_CMD_LOCK 'L'
#define UART_CMD_HOME 'H'
#define UART_CMD_AWAY 'A'
#define UART_CMD_INTRUSION 'W'
#define UART_CMD_CLEAR_INTRUSION 'S'
#define UART_CMD_GAS 'G'
#define UART_CMD_CLEAR_GAS 'N'

// --- 1. KHAI BAO BUS DU LIEU ADC0804 (PORT 0) ---
#define ADC_DATA P0         // D0..D7 noi P0.0..P0.7

// --- 2. KHAI BAO LED 7 DOAN DOI CATHODE CHUNG (PORT 1 & PORT 3) ---
#define SEG_DATA P1         // SEG_A..SEG_DP noi P1.0..P1.7
sbit SEG_1    = P3^3;       // Chon chu so hang chuc (0 = sang)
sbit SEG_2    = P3^4;       // Chon chu so hang don vi (0 = sang)

// --- 3. KHAI BAO LCD1, RELAY MAY LANH & COI BAO (PORT 2) ---
sbit LCD_RS   = P2^0;
sbit LCD_EN   = P2^1;
sbit RL_AC    = P2^2;       // Dieu khien Relay RL1 May lanh (1 = bat)
sbit BUZZ_IN  = P2^3;       // Dieu khien Loa bao dong (0 = keu, 1 = tat)
sbit LCD_D4   = P2^4;
sbit LCD_D5   = P2^5;
sbit LCD_D6   = P2^6;
sbit LCD_D7   = P2^7;

// --- 4. KHAI BAO CAM BIEN GAS, QUAT & UART MEM VE U1 (PORT 3) ---
sbit GAS_IN   = P3^2;       // Cam bien khi Gas/Khoi (1 = ro ri gas)
sbit FAN1_IN  = P3^5;       // Dieu khien Quat dung F1 qua Q1 (1 = quay)
sbit U2_TX    = P3^7;       // Chan phat UART mem 9600 bps gui ve U1 (P3.0)

// Bang ma LED 7 doan Cathode chung (0 -> 9)
unsigned char code MA_7DOAN[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

// --- BIEN TOAN CUC ---
unsigned char nhiet_do = 26;
bit he_thong_mo = 0;        // 0: Dang khoa, 1: Da mo khoa tu U1
bit che_do_home = 1;        // 1: O nha, 0: Di vang
bit da_bao_gas  = 0;
bit bao_trom = 0;

// --- HAM DELAY ---
void delay_ms(unsigned int ms) {
    unsigned int i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 114; j++);
}

// --- UART PHAN CUNG (NHAN TU U1 QUA P3.0, GUI LEN VIRTUAL TERMINAL QUA P3.1) ---
void UART_Init(void) {
    TMOD = 0x20;    // Timer 1, che do 2
    TH1  = 0xFD;    // Baud 9600 bps (11.0592 MHz)
    SCON = 0x50;    // Mode 1 (8-bit UART)
    TR1  = 1;
    U2_TX = 1;      // Trang thai nghi muc cao cho chan phat mem P3.7
}

void UART_SendChar(unsigned char c) {
    SBUF = c;
    while (TI == 0);
    TI = 0;
}

void UART_SendString(char *s) {
    while (*s) UART_SendChar(*s++);
}

// --- UART MEM GUI PHAN HOI TU P3.7 (U2_TX) VE P3.0 CUA U1 (9600 BPS) ---
void Delay_Bit_9600(void) {
    unsigned char i;
    for (i = 0; i < 20; i++); // Can chinh tre ~104us tai 11.0592 MHz
}

void U2_SendToMaster(unsigned char dat) {
    unsigned char i;
    U2_TX = 0;              // Start bit
    Delay_Bit_9600();
    for (i = 0; i < 8; i++) {
        U2_TX = (dat >> i) & 0x01;
        Delay_Bit_9600();
    }
    U2_TX = 1;              // Stop bit
    Delay_Bit_9600();
    Delay_Bit_9600();
}

// --- DIEU KHIEN MAN HINH LCD1 (4-BIT) ---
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
    LCD_Cmd(0x28);
    LCD_Cmd(0x0C);
    LCD_Cmd(0x06);
    LCD_Cmd(0x01);
}

// --- QUET LED 7 DOAN DOI HIEN THI NHIET DO ---
void Quet_LED7Doan(unsigned char t) {
    unsigned char chuc;
    unsigned char donvi;

    /* Two digits cannot represent readings above 99. */
    if (t > 99) t = 99;
    chuc = t / 10;
    donvi = t % 10;

    // Hien thi hang chuc (SEG_1 = 0)
    SEG_1 = 1; SEG_2 = 1;
    SEG_DATA = MA_7DOAN[chuc];
    SEG_1 = 0;
    delay_ms(3);
    SEG_1 = 1;

    // Hien thi hang don vi (SEG_2 = 0)
    SEG_DATA = MA_7DOAN[donvi];
    SEG_2 = 0;
    delay_ms(3);
    SEG_2 = 1;
}
sbit ADC_WR = P3^6; // Noi vao chan 3 (WR) cua ADC0804

unsigned char Doc_NhietDo_LM35(void) {
    unsigned int adc_val;
    ADC_WR = 0;         // Tao xung bat dau chuyen doi ADC
    delay_ms(1);
    ADC_WR = 1;
    delay_ms(2);        // Cho ADC chuyen doi xong (~100us)
    ADC_DATA = 0xFF;
    adc_val = ADC_DATA;
    return (unsigned char)adc_val;  // 1 buoc ADC = dung 1 do C
}

void CapNhat_LCD1(void) {
    LCD_GotoXY(0, 0);
    LCD_String("NHIET DO: ");
    if (nhiet_do >= 100) LCD_Char((nhiet_do / 100) + '0');
    LCD_Char(((nhiet_do / 10) % 10) + '0');
    LCD_Char((nhiet_do % 10) + '0');
    LCD_Char(0xDF); // Ky hieu do (�)
    LCD_String("C  ");

    LCD_GotoXY(0, 1);
    if (GAS_IN == 1) {
        LCD_String("CANH BAO KHI GAS");
    } else if (!he_thong_mo) {
        LCD_String("HE THONG: KHOA  ");
    } else {
        LCD_String(FAN1_IN ? "QUAT:ON  " : "QUAT:OFF ");
        LCD_String(RL_AC   ? "AC:ON  "   : "AC:OFF ");
    }
}

void main(void) {
    unsigned int dem_vong = 0;

    // Khoi tao ngo ra an toan
    ADC_DATA = 0xFF;
    SEG_1 = 1; SEG_2 = 1;
    RL_AC   = 0;        // Tat May lanh
    FAN1_IN = 0;        // Tat Quat
    BUZZ_IN = 1;        // Tat Loa (tich cuc muc 0)
    GAS_IN  = 1;        // Release P3.2 so the external sensor can drive the input

    UART_Init();
    LCD_Init();
    UART_SendString("\r\n=== HE THONG SMART HOME KHOI DONG ===\r\n");

    while (1) {
        // 1. NHAN LENH DIEU KHIEN TU U1 (MASTER)
        if (RI == 1) {
            char cmd = SBUF;
            RI = 0;
            if (cmd == UART_CMD_UNLOCK) {
                he_thong_mo = 1;
                UART_SendString("[INFO] Mo khoa he thong thanh cong!\r\n");
            } else if (cmd == UART_CMD_LOCK) {
                he_thong_mo = 0;
                FAN1_IN = 0;
                RL_AC   = 0;
                bao_trom = 0;
                UART_SendString("[INFO] Da khoa he thong & tat thiet bi.\r\n");
            } else if (cmd == UART_CMD_HOME) {
                che_do_home = 1;
                UART_SendString("[MODE] Chuyen sang che do O NHA.\r\n");
            } else if (cmd == UART_CMD_AWAY) {
                che_do_home = 0;
                UART_SendString("[MODE] Chuyen sang che do DI VANG.\r\n");
            } else if (cmd == UART_CMD_INTRUSION) {
                bao_trom = 1; // Ghi nhan bao dong chong trom
                UART_SendString("[ALARM] CANH BAO XAM NHAP TRAI PHEP!\r\n");
            } else if (cmd == UART_CMD_CLEAR_INTRUSION) {
                bao_trom = 0; // Xoa bao dong chong trom
            }
        }

        // 2. GIAM SAT CAM BIEN KHI GAS / KHOI (UU TIEN CAO NHAT)
        if (GAS_IN == 1) {
            BUZZ_IN = 0;    // Bat coi bao dong
            FAN1_IN = 0;    // Tat quat F1
            if (!da_bao_gas) {
                da_bao_gas = 1;
                U2_SendToMaster(UART_CMD_GAS); // Bao U1 mo cua + keo rem thoat hiem
                UART_SendString("[DANGER] PHAT HIEN RO RI KHI GAS / KHOI!\r\n");
            }
        } else {
            if (da_bao_gas) {
                da_bao_gas = 0;
                BUZZ_IN = !bao_trom; // Giu coi neu van con bao dong chong trom
                U2_SendToMaster(UART_CMD_CLEAR_GAS);  // Bao Master het gas de tat canh bao & quat hut
                UART_SendString("[SAFE] Nong do khi Gas da an toan.\r\n");
            }
        }

        // 3. DOC NHIET DO & DIEU KHIEN QUAT / MAY LANH
        dem_vong++;
        if (dem_vong >= 15) {
            dem_vong = 0;
            nhiet_do = Doc_NhietDo_LM35();

            if (he_thong_mo && !da_bao_gas) {
                if (nhiet_do > 37) {
                    FAN1_IN = 0; // Tren 37 do: Tat quat
                    RL_AC   = 1; // Bat May lanh
                } else if (nhiet_do >= 30) {
                    RL_AC   = 0; // Tu 30 den 37 do: Tat May lanh
                    FAN1_IN = 1; // Bat Quat F1
                } else {
                    FAN1_IN = 0; // Duoi 30 do: Tat ca hai
                    RL_AC   = 0;
                }
            } else {
                // Chua mo khoa he thong: tat Quat va May lanh
                FAN1_IN = 0;
                RL_AC   = 0;
            }
            CapNhat_LCD1();
        }

        /* Gas takes priority over lock and intrusion-clear commands. */
        BUZZ_IN = !(da_bao_gas || bao_trom);

        // 4. QUET LIEN TUC LED 7 DOAN HIEN THI NHIET DO
        Quet_LED7Doan(nhiet_do);
    }
}