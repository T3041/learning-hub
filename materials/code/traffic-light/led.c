#include <reg51.h>

//==================== ?????? ====================
sbit KEY1 = P1^0;   // ?????? + ????????????????
sbit KEY2 = P1^1;   // ????+?????
sbit KEY3 = P1^2;   // ?????? + ???????????????
sbit KEY4 = P1^3;   // ?????????

// 6?????????? 1????
sbit LED1 = P2^0;
sbit LED2 = P2^1;
sbit LED3 = P2^2;
sbit LED4 = P2^3;
sbit LED5 = P2^4;
sbit LED6 = P2^5;

// ????????????1?? 0??
sbit EW_RED  = P2^0;
sbit EW_GREEN= P2^1;
sbit EW_YELLOW=P2^2;

// ???????????1?? 0??
sbit NS_RED  = P2^3;
sbit NS_GREEN= P2^4;
sbit NS_YELLOW=P2^5;

// ??????
sbit DOT = P2^7;
sbit P0_4 = P0^4;  // ???????1???????
sbit P0_5 = P0^5;  // ???????2???????
sbit P0_6 = P0^6;  // ???????2????????
sbit P0_7 = P0^7;  // ???????1????????

//==================== ?????? ====================
unsigned char sec_l=0, sec_h=0;
unsigned char min_l=0, min_h=0;

bit run_flag = 0;
bit led_flag = 0;
unsigned int count_100ms = 0;
unsigned char scan = 0;

// ?????
unsigned char led_index = 0;
unsigned int led_count  = 0;
bit led_bidirectional = 0;
bit led_dir = 0;

//======== ??????????????????========
#define EW_GREEN_TIME 20  // ???????
#define EW_YELLOW_TIME 5  // ???????
#define NS_GREEN_TIME 20  // ??????
#define NS_YELLOW_TIME 5  // ??????

// ?????????????????
bit traffic_mode = 0;
unsigned char traffic_state = 0;  // 0:???? 1:???? 2:???? 3:???
unsigned char ew_time = 0;        // ?????????????2??
unsigned char ns_time = 0;        // ????????????2??
bit yellow_flag = 0;
unsigned int ms_cnt = 0;
unsigned int flash_ms = 0;

// ????????
bit remind_enable = 1;
bit remind_flash = 0;
unsigned char flash_times = 0;
unsigned int flash_timer = 0;

// ???????
unsigned int key1_press_time=0;
bit key1_long_flag=0;
unsigned int key3_press_time=0;
bit key3_long_flag=0;



//==================== ???????? ====================
void display_scan(void);
void delay_ms(unsigned int ms);
void Timer0_Init(void);
void Key_Scan(void);
void Time_Reset(void);
void LED_Control(void);
void Traffic_Proc(void);
void Remind_Process(void);

//==================== ?????? ====================
void main(void)
{
    Timer0_Init();
	 // Proteus ??? BCD ??? DP ?????????????????????? display_scan() ?? DOT ????
	 DOT = 1;
	 P2 &= 0xC0;
    LED1=LED2=LED3=LED4=LED5=LED6=0;
    EW_GREEN=EW_RED=EW_YELLOW=0;
    NS_GREEN=NS_RED=NS_YELLOW=0;

    while(1)
    {
        Key_Scan();
    }
}

//==================== ?????1ms?? ====================
void Timer0_ISR(void) interrupt 1
{
    TH0 = 0xFC;
    TL0 = 0x18;
    display_scan();

    // ???????
    if(KEY1 == 0) key1_press_time++;
    if(KEY3 == 0 && led_flag) key3_press_time++;

    if(!run_flag) return;

    ms_cnt++;
    flash_ms++;

    if(!traffic_mode)
    {
        count_100ms++;
        if(count_100ms >= 100)
        {
            count_100ms=0;
            sec_l++;
            if(sec_l>=10){sec_l=0;sec_h++;}
            if(sec_h>=6){sec_h=0;min_l++;}
            if(min_l>=10){min_l=0;min_h++;}
            if(min_h>=6) min_h=0;

            if(remind_enable && sec_h==0 && sec_l==0)
            {
                remind_flash=1;
                flash_times=0;
                flash_timer=0;
            }
        }
        Remind_Process();
        if(led_flag) LED_Control();
    }
    else
    {
        if(ms_cnt >= 100)
        {
            ms_cnt=0;
            if(ew_time>0) ew_time--;
            if(ns_time>0) ns_time--;
        }
        Traffic_Proc();
    }
}

//==================== ???????? ====================
void Remind_Process(void)
{
    if(!remind_enable || led_flag || traffic_mode) return;
    if(remind_flash)
    {
        flash_timer++;
        if(flash_timer >= 200)
        {
            flash_timer=0;
            LED1=~LED1; LED2=~LED2; LED3=~LED3;
            LED4=~LED4; LED5=~LED5; LED6=~LED6;

            if(LED1==0)
            {
                flash_times++;
                if(flash_times>=3)
                {
                    remind_flash=0;
                    flash_times=0;
                    LED1=LED2=LED3=LED4=LED5=LED6=0;
                }
            }
        }
    }
}

//==================== ??????????????????????????====================
void Traffic_Proc(void)
{
    switch(traffic_state)
    {
        //---------------------
        // 0?????????
        //---------------------
        case 0:
            yellow_flag=0; flash_ms=0;
            EW_GREEN=1; EW_RED=0; EW_YELLOW=0;
            NS_GREEN=0; NS_RED=1; NS_YELLOW=0;

            if(ew_time == 0)
            {
                traffic_state=1;
                ew_time=EW_YELLOW_TIME;  // ??????????????????????
                EW_GREEN=0;
            }
            break;

        //---------------------
        // 1?????????
        //---------------------
        case 1:
            EW_GREEN=0; EW_RED=0;
            NS_GREEN=0; NS_RED=1; NS_YELLOW=0;

            if(flash_ms >= 500)
            {
                flash_ms=0;
                yellow_flag=~yellow_flag;
                EW_YELLOW=yellow_flag;
            }

            if(ew_time == 0)
            {
                traffic_state=2;
                ew_time=NS_GREEN_TIME + NS_YELLOW_TIME;  // ?????????????=??????????
                ns_time=NS_GREEN_TIME;                   // ?????????????
                EW_YELLOW=0;
                yellow_flag=0;
            }
            break;

        //---------------------
        // 2????????
        //---------------------
        case 2:
            yellow_flag=0; flash_ms=0;
            NS_GREEN=1; NS_RED=0; NS_YELLOW=0;
            EW_GREEN=0; EW_RED=1; EW_YELLOW=0;

            if(ns_time == 0)
            {
                traffic_state=3;
                ns_time=NS_YELLOW_TIME;  // ?????????????????????
                NS_GREEN=0;
            }
            break;

        //---------------------
        // 3????????
        //---------------------
        case 3:
            NS_GREEN=0; NS_RED=0;
            EW_GREEN=0; EW_RED=1; EW_YELLOW=0;

            if(flash_ms >= 500)
            {
                flash_ms=0;
                yellow_flag=~yellow_flag;
                NS_YELLOW=yellow_flag;
            }

            if(ns_time == 0)
            {
                traffic_state=0;
                ns_time=EW_GREEN_TIME + EW_YELLOW_TIME;  // ??????????=??????????
                ew_time=EW_GREEN_TIME;                   // ??????????????
                NS_YELLOW=0;
                yellow_flag=0;
            }
            break;
    }
}

//==================== ????? ====================
void LED_Control(void)
{
    led_count++;
    if(led_count >= 500)
    {
        led_count=0;
        LED1=LED2=LED3=LED4=LED5=LED6=0;
        switch(led_index)
        {
            case 0: LED1=1; break;
            case 1: LED2=1; break;
            case 2: LED3=1; break;
            case 3: LED4=1; break;
            case 4: LED5=1; break;
            case 5: LED6=1; break;
        }

        if(!led_bidirectional)
        {
            led_index++;
            if(led_index>=6) led_index=0;
        }
        else
        {
            if(led_dir==0)
            {
                led_index++;
                if(led_index>=5) led_dir=1;
            }
            else
            {
                led_index--;
                if(led_index<=0) led_dir=0;
            }
        }
    }
}

//==================== ??????? ====================
void Key_Scan(void)
{
    // KEY1
    if(KEY1==0)
    {
        delay_ms(10);
        if(KEY1==0)
        {
            traffic_mode=0;
            key1_press_time=0;
            key1_long_flag=0;
            while(KEY1==0)
            {
                if(key1_press_time>=1000 && !key1_long_flag)
                {
                    key1_long_flag=1;
                    remind_enable=~remind_enable;
                    LED1=1; delay_ms(100); LED1=0;
                }
            }
            if(!key1_long_flag) run_flag=~run_flag;
        }
    }

    // KEY2
    if(KEY2==0)
    {
        delay_ms(10);
        if(KEY2==0)
        {
            traffic_mode=0;
            Time_Reset();
            led_index=0; led_count=0;
            //LED1=LED2=LED3=LED4=LED5=LED6=0;
				// ????? P2.0~P2.5?????? P2.6??P2.7??????????
            P2 &= 0xC0;
            run_flag=1;
            led_flag=1;
            led_bidirectional=0;
            led_dir=0;
            while(KEY2==0);
        }
    }

    // KEY3
    if(KEY3==0)
    {
        delay_ms(10);
        if(KEY3==0)
        {
            if(led_flag)
            {
                key3_press_time=0;
                key3_long_flag=0;
                while(KEY3==0)
                {
                    if(key3_press_time>=2000 && !key3_long_flag)
                    {
                        key3_long_flag=1;
                        led_bidirectional=~led_bidirectional;
                        led_dir=0;
                        LED1=LED2=LED3=LED4=LED5=LED6=1;
                        delay_ms(150);
                        LED1=LED2=LED3=LED4=LED5=LED6=0;
                    }
                }
                if(!key3_long_flag)
                {
                    run_flag=0;
                    led_flag=0;
                }
            }
            else
            {
                run_flag=0;
                led_flag=0;
            }
            while(KEY3==0);
        }
    }

    // KEY4 ?????????
    if(KEY4==0)
    {
        delay_ms(10);
        if(KEY4==0)
        {
            traffic_mode=1;
            run_flag=1;
            traffic_state=0;
            // ???????????????????
            ew_time=EW_GREEN_TIME;
            ns_time=EW_GREEN_TIME + EW_YELLOW_TIME;
            yellow_flag=0;
            flash_ms=0;
            ms_cnt=0;

            EW_GREEN=1; EW_RED=0; EW_YELLOW=0;
            NS_GREEN=0; NS_RED=1; NS_YELLOW=0;
            while(KEY4==0);
        }
    }
}

//==================== ??????? ====================
void Time_Reset(void)
{
    sec_l=sec_h=min_l=min_h=0;
    count_100ms=0;
}

//==================== ???????? ====================
void display_scan(void)
{
    // DP??????????????“????”?????????2??scan==1?? DP
    // ??????????? scan==1 ?? 0/2/3????????? DP??? scan ?????
    if(traffic_mode == 0 && scan == 1) DOT = 0;  // ?
    else                               DOT = 1;  // ?

    P0=0xFF;
    P0_4=P0_5=P0_6=P0_7=0;

    if(traffic_mode && run_flag)
    {
        // ??2????????????????
        unsigned char ns_h=ns_time/10;
        unsigned char ns_l=ns_time%10;
        // ??2?????????????????
        unsigned char ew_h=ew_time/10;
        unsigned char ew_l=ew_time%10;

        switch(scan)
        {
            case 0: P0=ns_h; P0_4=1; break;
            case 1: P0=ns_l; P0_5=1; break;
            case 2: P0=ew_h; P0_6=1; break;
            case 3: P0=ew_l; P0_7=1; break;
        }
    }
    else
    {
        // ??????
        switch(scan)
        {
            case 0: P0=min_h; P0_4=1; break;
            case 1: P0=min_l; P0_5=1; break;
            case 2: P0=sec_h; P0_6=1; break;
            case 3: P0=sec_l; P0_7=1; break;
        }
    }
    scan++;
    if(scan>=4) scan=0;
}

//==================== ?????????? ====================
void Timer0_Init(void)
{
    TMOD |= 0x01;
    TH0 = 0xFC;
    TL0 = 0x18;
    ET0 = 1;
    EA  = 1;
    TR0 = 1;
}

//==================== ??? ====================
void delay_ms(unsigned int ms)
{
    unsigned int i,j;
    for(i=0; i<ms; i++)
        for(j=0; j<110; j++);
}
