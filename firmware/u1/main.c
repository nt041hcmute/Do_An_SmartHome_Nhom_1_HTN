
#include <REGX52.H>

#define SO_THIET_BI 15
#define SO_NUT 4

#define LCD1 1
#define LCD2 2
#define LCD_DIA_CHI 0x4E

// ================= CHAN NUT NHAN =================

sbit UP   = P1^0;
sbit DOWN = P1^1;
sbit YES  = P1^2;
sbit NO   = P1^3;

// ================= CHAN LCD =================

sbit SDA1 = P2^0;
sbit SCL1 = P2^1;

sbit SDA2 = P2^2;
sbit SCL2 = P2^3;

// ================= BIEN HE THONG =================

unsigned char led[SO_THIET_BI] = {0};
unsigned char chon = 0;

unsigned char nut_hien_tai[SO_NUT];
unsigned char nut_truoc[SO_NUT] = {1, 1, 1, 1};
unsigned char nut_nhan[SO_NUT] = {0};
unsigned char nut_dem[SO_NUT] = {0};

volatile unsigned char tick10ms = 0;
unsigned char cap_nhat_lcd = 1;

// ================= I2C DUNG CHUNG CHO 2 LCD =================

void I2C_Start(unsigned char lcd)
{
    if(lcd == LCD1)
    {
        SDA1 = 1;
        SCL1 = 1;
        SDA1 = 0;
        SCL1 = 0;
    }
    else
    {
        SDA2 = 1;
        SCL2 = 1;
        SDA2 = 0;
        SCL2 = 0;
    }
}

void I2C_Stop(unsigned char lcd)
{
    if(lcd == LCD1)
    {
        SDA1 = 0;
        SCL1 = 1;
        SDA1 = 1;
    }
    else
    {
        SDA2 = 0;
        SCL2 = 1;
        SDA2 = 1;
    }
}

void I2C_Gui(unsigned char lcd, unsigned char x)
{
    unsigned char i;

    for(i = 0; i < 8; i++)
    {
        if(lcd == LCD1)
        {
            SDA1 = (x & 0x80) ? 1 : 0;
            SCL1 = 1;
            SCL1 = 0;
        }
        else
        {
            SDA2 = (x & 0x80) ? 1 : 0;
            SCL2 = 1;
            SCL2 = 0;
        }

        x <<= 1;
    }

    if(lcd == LCD1)
    {
        SDA1 = 1;
        SCL1 = 1;
        SCL1 = 0;
    }
    else
    {
        SDA2 = 1;
        SCL2 = 1;
        SCL2 = 0;
    }
}

void PCF_Gui(unsigned char lcd, unsigned char x)
{
    I2C_Start(lcd);
    I2C_Gui(lcd, LCD_DIA_CHI);
    I2C_Gui(lcd, x);
    I2C_Stop(lcd);
}

// ================= CAC HAM LCD DUNG CHUNG =================

void LCD_Nibble(unsigned char lcd, unsigned char x, unsigned char rs)
{
    unsigned char data_lcd;

    data_lcd = (x & 0xF0) | 0x08 | rs;

    PCF_Gui(lcd, data_lcd | 0x04);
    PCF_Gui(lcd, data_lcd);
}

void LCD_Gui(unsigned char lcd, unsigned char x, unsigned char rs)
{
    LCD_Nibble(lcd, x, rs);
    LCD_Nibble(lcd, x << 4, rs);
}

void LCD_Lenh(unsigned char lcd, unsigned char x)
{
    LCD_Gui(lcd, x, 0);
}

void LCD_KyTu(unsigned char lcd, unsigned char x)
{
    LCD_Gui(lcd, x, 1);
}

void LCD_Chuoi(unsigned char lcd, char *s)
{
    while(*s)
    {
        LCD_KyTu(lcd, *s);
        s++;
    }
}

void LCD_ViTri(unsigned char lcd, unsigned char hang, unsigned char cot)
{
    if(hang == 1)
        LCD_Lenh(lcd, 0x80 + cot - 1);
    else
        LCD_Lenh(lcd, 0xC0 + cot - 1);
}

void LCD_Xoa(unsigned char lcd)
{
    unsigned char i;

    LCD_ViTri(lcd, 1, 1);

    for(i = 0; i < 16; i++)
        LCD_KyTu(lcd, ' ');

    LCD_ViTri(lcd, 2, 1);

    for(i = 0; i < 16; i++)
        LCD_KyTu(lcd, ' ');

    LCD_ViTri(lcd, 1, 1);
}

void LCD_Init(unsigned char lcd)
{
    LCD_Nibble(lcd, 0x30, 0);
    LCD_Nibble(lcd, 0x30, 0);
    LCD_Nibble(lcd, 0x30, 0);
    LCD_Nibble(lcd, 0x20, 0);

    LCD_Lenh(lcd, 0x28);
    LCD_Lenh(lcd, 0x0C);
    LCD_Lenh(lcd, 0x06);

    LCD_Xoa(lcd);
}

// ================= HIEN THI MENU LCD1 =================

void LCD_Menu(void)
{
    LCD_ViTri(LCD1, 1, 1);
    LCD_Chuoi(LCD1, "THIET BI: ");

    LCD_KyTu(LCD1, (chon + 1) / 10 + '0');
    LCD_KyTu(LCD1, (chon + 1) % 10 + '0');

    LCD_Chuoi(LCD1, "    ");

    LCD_ViTri(LCD1, 2, 1);
    LCD_Chuoi(LCD1, "TRANG THAI: ");

    if(led[chon])
        LCD_Chuoi(LCD1, "ON ");
    else
        LCD_Chuoi(LCD1, "OFF");
}

// ================= UART =================

void UART_Init(void)
{
    SCON = 0x50;

    TMOD = (TMOD & 0x0F) | 0x20;

    TH1 = 0xFD;
    TL1 = 0xFD;

    TR1 = 1;
}

void UART_Send(unsigned char lenh)
{
    SBUF = lenh;

    while(TI == 0);

    TI = 0;
}

// ================= TIMER 0: 10MS =================

void Timer0_Init(void)
{
    TMOD = (TMOD & 0xF0) | 0x01;

    TH0 = 0xDC;
    TL0 = 0x00;

    ET0 = 1;
    EA = 1;
    TR0 = 1;
}

void Timer0_ISR(void) interrupt 1
{
    TH0 = 0xDC;
    TL0 = 0x00;

    tick10ms = 1;
}

// ================= QUET NUT =================

void Button_Scan(void)
{
    unsigned char i;

    nut_hien_tai[0] = UP;
    nut_hien_tai[1] = DOWN;
    nut_hien_tai[2] = YES;
    nut_hien_tai[3] = NO;

    for(i = 0; i < SO_NUT; i++)
    {
        nut_nhan[i] = 0;

        if(nut_hien_tai[i] != nut_truoc[i])
        {
            if(nut_dem[i] < 3)
                nut_dem[i]++;

            if(nut_dem[i] >= 3)
            {
                nut_truoc[i] = nut_hien_tai[i];
                nut_dem[i] = 0;

                if(nut_truoc[i] == 0)
                    nut_nhan[i] = 1;
            }
        }
        else
        {
            nut_dem[i] = 0;
        }
    }
}

// ================= DIEU KHIEN THIET BI =================

void Device_Control(unsigned char index)
{
    if(index >= SO_THIET_BI)
        return;

    if(led[index] == 0)
    {
        led[index] = 1;
        UART_Send(index + 1);
    }
    else
    {
        led[index] = 0;
        UART_Send(index + 129);
    }

    cap_nhat_lcd = 1;
}

// ================= TAT TAT CA =================

void All_Device_Off(void)
{
    unsigned char i;

    for(i = 0; i < SO_THIET_BI; i++)
    {
        if(led[i] == 1)
        {
            led[i] = 0;
            UART_Send(i + 129);
        }
    }

    cap_nhat_lcd = 1;
}

// ================= XU LY MENU =================

void Menu_Process(void)
{
    if(nut_nhan[0])
    {
        if(chon == 0)
            chon = SO_THIET_BI - 1;
        else
            chon--;

        cap_nhat_lcd = 1;
    }

    if(nut_nhan[1])
    {
        chon++;

        if(chon >= SO_THIET_BI)
            chon = 0;

        cap_nhat_lcd = 1;
    }

    if(nut_nhan[2])
        Device_Control(chon);

    if(nut_nhan[3])
        All_Device_Off();
}

// ================= MAIN =================

void main(void)
{
    UART_Init();
    LCD_Init(LCD1);
    LCD_Init(LCD2);

    Timer0_Init();
    LCD_Menu();
    LCD_ViTri(LCD2, 1, 1);
    LCD_Chuoi(LCD2, "WEBCAM");

    while(1)
    {
        if(tick10ms)
        {
            tick10ms = 0;
            Button_Scan();
            Menu_Process();
            if(cap_nhat_lcd)
            {
                LCD_Menu();
                cap_nhat_lcd = 0;
            }
        }
    }
}
