
#include <REGX52.H>

#define SO_THIET_BI 15

// ================= MANG TRANG THAI =================
volatile unsigned char device_state[SO_THIET_BI] = {0};

volatile unsigned char update_flag = 0;

// ================= UART =================
void UART_Init(void)
{
    SCON = 0x50;

    TMOD = (TMOD & 0x0F) | 0x20;

    TH1 = 0xFD;
    TL1 = 0xFD;

    ES = 1;
    EA = 1;

    TR1 = 1;
}

// ================= CAP NHAT THIET BI =================
void Update_Device(void)
{
    unsigned char i;
    unsigned char port1_value = 0;
    unsigned char port2_value = 0;

    // Thiet bi 1-8: P1.0 den P1.7
    for(i = 0; i < 8; i++)
    {
        if(device_state[i])
            port1_value |= (1 << i);
    }

    // Thiet bi 9-15: P2.0 den P2.6
    for(i = 0; i < 7; i++)
    {
        if(device_state[i + 8])
            port2_value |= (1 << i);
    }

    P1 = port1_value;

    // Giu nguyen P2.7
    P2 = (P2 & 0x80) | port2_value;
}

// ================= UART INTERRUPT =================
void UART_ISR(void) interrupt 4
{
    unsigned char command;
    unsigned char index;

    if(RI)
    {
        command = SBUF;
        RI = 0;

        // LENH BAT: 1-15
        if(command >= 1 && command <= SO_THIET_BI)
        {
            index = command - 1;

            device_state[index] = 1;
            update_flag = 1;
        }

        // LENH TAT: 129-143
        else if(command >= 129 &&
                command <= (128 + SO_THIET_BI))
        {
            index = command - 129;

            device_state[index] = 0;
            update_flag = 1;
        }
    }

    if(TI)
    {
        TI = 0;
    }
}

// ================= MAIN =================
void main(void)
{
    UART_Init();

    P1 = 0x00;
    P2 = 0x00;

    while(1)
    {
        if(update_flag)
        {
            update_flag = 0;

            Update_Device();
        }
    }
}
