/*
 * 交通灯课程设计 - 叠加功能
 * 功能说明：
 *   1. 状态4（分秒计时）：四只数码管显示分秒（XX:XX），按键1控制开始/结束
 *   2. 跑马灯：LED1-LED6依次亮，按键2启动，按键3暂停
 *   3. 交通灯：按键4启动/结束，东/北路口交替绿灯，数码管倒计时
 *      创新功能：行人请求按钮（交通灯模式下按下按键1）
 *          - 两组红绿灯同时亮黄灯2秒
 *          - 之后交替红绿灯色（黄灯视为绿灯），保持3秒
 *          - 3秒结束后恢复原红绿灯状态
 *      兼容性：交通灯模式下按键1-3不响应，按键4结束交通灯
 * 硬件：STC89C52RC单片机，74LS47 BCD译码器，共阳数码管
 * LED连接：
 *       - 北边路口：P2.0（绿），P2.1（红），P2.2（黄）
 *       - 东边路口：P2.3（绿），P2.4（红），P2.5（黄）
 * 按键：P1.0（按键1），P1.1（按键2），P1.2（按键3），P1.3（按键4）
 * 显示：P0口控制BCD码和位选
 *       - 分十位（东十位）：P0.4=1
 *       - 分个位（东个位）：P0.5=1
 *       - 秒十位（北十位）：P0.6=1
 *       - 秒个位（北个位）：P0.7=1
 */
#include <reg52.h>

#define uchar unsigned char
#define uint unsigned int

sbit KEY1 = P1^0;  // 按键1：分秒计时开始/结束
sbit KEY2 = P1^1;  // 按键2：跑马灯启动
sbit KEY3 = P1^2;  // 按键3：跑马灯暂停
sbit KEY4 = P1^3;  // 按键4：交通灯

// 速度参数配置（测试时可修改这些参数加快速度）
#define TIMER1_SPEED 10    // 分秒计时速度：20次50ms中断=1秒（正常速度），改为1=加速20倍
#define TIMER2_SPEED 10    // 跑马灯速度：20次50ms中断=1秒（正常速度）
#define TRAFFIC_SPEED 10   // 交通灯速度：20次50ms中断=1秒（正常速度）

// BCD码映射表（针对74LS47的引脚连接：D(P0.3) C(P0.2) B(P0.1) A(P0.0)）
uchar code bcd_map[10] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09
};

// 全局变量 - 分秒计时（功能1）
uchar min_count1 = 0;       // 分钟计数值（0-59）
uchar min_ge1 = 0;          // 分个位数字（0-9）
uchar min_shi1 = 0;         // 分十位数字（0-5）
uchar sec_count1 = 0;       // 秒计数值（0-59）
uchar sec_ge1 = 0;          // 秒个位数字（0-9）
uchar sec_shi1 = 0;         // 秒十位数字（0-5）
bit run_flag1 = 0;          // 运行标志（1=运行，0=停止）

// 全局变量 - 跑马灯（功能2）
uchar min_count2 = 0;       // 分钟计数值（0-59）
uchar min_ge2 = 0;          // 分个位数字（0-9）
uchar min_shi2 = 0;         // 分十位数字（0-5）
uchar sec_count2 = 0;       // 秒计数值（0-59）
uchar sec_ge2 = 0;          // 秒个位数字（0-9）
uchar sec_shi2 = 0;         // 秒十位数字（0-5）
uchar led_index = 0;        // LED索引（0-5，对应LED1-LED6）
bit run_flag2 = 0;          // 运行标志（1=运行，0=停止）

// 全局变量 - 交通灯（功能3）
uchar traffic_state = 0;     // 交通灯状态（0-3正常，4=行人黄灯，5=行人交替，6=恢复，7=紧急模式）
uchar north_count = 25;      // 北边倒计时
uchar north_ge = 0;          // 北边倒计时个位
uchar north_shi = 0;         // 北边倒计时十位
uchar east_count = 20;       // 东边倒计时
uchar east_ge = 0;           // 东边倒计时个位
uchar east_shi = 0;          // 东边倒计时十位
uchar pedestrian_count = 0;   // 行人倒计时
uchar saved_state = 0;       // 保存原来的交通灯状态（临时用）
uchar saved_normal_state = 0; // 保存上一次的正常交通灯状态（0-3）
uchar saved_north = 0;       // 保存原来的北边倒计时
uchar saved_east = 0;        // 保存原来的东边倒计时
bit saved_north_green = 0;   // 保存北边是否为绿灯/黄灯（视为绿灯）
bit saved_east_green = 0;    // 保存东边是否为绿灯/黄灯（视为绿灯）
bit traffic_blink = 0;       // 黄灯闪烁标志
bit pedestrian_request = 0;   // 行人请求标志
bit pedestrian_active = 0;    // 行人绿灯激活标志
bit emergency_request = 0;    // 紧急模式请求标志
bit emergency_active = 0;     // 紧急模式激活标志
uchar emergency_count = 0;    // 紧急模式倒计时
bit run_flag3 = 0;           // 运行标志（1=运行，0=停止）
uchar key1_long_press = 0;   // 按键1长按计数
bit key1_pressed = 0;        // 按键1是否按下过

// 共享变量
uint timer1_count = 0;        // 分秒计时计数器
uint timer2_count = 0;        // 跑马灯计数器
uint traffic_count = 0;       // 交通灯计数器
uchar scan_flag = 0;          // 扫描标志（用于动态扫描数码管）
uchar display_mode = 0;       // 显示模式（0=分秒计时，1=跑马灯，2=交通灯）

// 函数声明
void Init_Timer0(void);       // 定时器0初始化
void DelayMs(uint x);         // 毫秒级延时
void Display_Smg(void);       // 数码管显示
void Key_Scan(void);          // 按键扫描
void LED_Control(void);       // LED控制
void Stop_All(void);          // 停止所有功能
void Reset_Timer1(void);      // 重置分秒计时
void Reset_Timer2(void);      // 重置跑马灯
void Reset_Traffic(void);     // 重置交通灯
void Traffic_Control(void);   // 交通灯控制

/**
 * 主函数
 */
void main()
{
    // 初始化端口
    P0 = 0x00;  // P0口初始化为0
    P1 = 0xFF;  // P1口上拉电阻
    P2 = 0x00;  // P2口初始化为0
    
    // 初始化变量
    min_count1 = 0;
    min_ge1 = 0;
    min_shi1 = 0;
    sec_count1 = 0;
    sec_ge1 = 0;
    sec_shi1 = 0;
    timer1_count = 0;
    
    min_count2 = 0;
    min_ge2 = 0;
    min_shi2 = 0;
    sec_count2 = 0;
    sec_ge2 = 0;
    sec_shi2 = 0;
    led_index = 0;
    timer2_count = 0;
    
    traffic_state = 0;
    north_count = 25;
    north_ge = 0;
    north_shi = 0;
    east_count = 20;
    east_ge = 0;
    east_shi = 0;
    traffic_blink = 0;
    traffic_count = 0;
    
    // 初始化定时器0
    Init_Timer0();
    
    // 主循环
    while(1)
    {
        Key_Scan();          // 按键扫描
        Display_Smg();       // 数码管显示
        LED_Control();       // LED控制
        Traffic_Control();   // 交通灯控制
        scan_flag++;         // 扫描标志递增
    }
}

/**
 * 停止所有功能
 * 功能：停止分秒计时、跑马灯和交通灯
 */
void Stop_All(void)
{
    run_flag1 = 0;  // 停止分秒计时
    run_flag2 = 0;  // 停止跑马灯
    run_flag3 = 0;  // 停止交通灯
}

/**
 * 重置分秒计时
 * 功能：将分秒计时的所有变量清零
 */
void Reset_Timer1(void)
{
    min_count1 = 0;
    min_ge1 = 0;
    min_shi1 = 0;
    sec_count1 = 0;
    sec_ge1 = 0;
    sec_shi1 = 0;
    timer1_count = 0;
}

/**
 * 重置跑马灯
 * 功能：将跑马灯的所有变量清零
 */
void Reset_Timer2(void)
{
    min_count2 = 0;
    min_ge2 = 0;
    min_shi2 = 0;
    sec_count2 = 0;
    sec_ge2 = 0;
    sec_shi2 = 0;
    led_index = 0;
    timer2_count = 0;
}

/**
 * 重置交通灯
 * 功能：将交通灯的所有变量重置为初始状态
 */
void Reset_Traffic(void)
{
    traffic_state = 0;
    north_count = 25;
    north_ge = 0;
    north_shi = 0;
    east_count = 20;
    east_ge = 0;
    east_shi = 0;
    pedestrian_count = 0;
    saved_state = 0;
    saved_normal_state = 0;
    saved_north = 0;
    saved_east = 0;
    saved_north_green = 0;
    saved_east_green = 0;
    traffic_blink = 0;
    pedestrian_request = 0;
    pedestrian_active = 0;
    emergency_request = 0;
    emergency_active = 0;
    emergency_count = 0;
    key1_long_press = 0;
    key1_pressed = 0;
    traffic_count = 0;
    P2 = 0x00;
}

/**
 * 定时器0初始化
 * 配置：模式1（16位定时器），50ms中断一次
 */
void Init_Timer0(void)
{
    TMOD = 0x01;                  // 定时器0模式1（16位）
    TH0 = (65536 - 50000) / 256;  // 定时50ms的高8位初值
    TL0 = (65536 - 50000) % 256;  // 定时50ms的低8位初值
    EA = 1;                       // 开总中断
    ET0 = 1;                      // 开定时器0中断
    TR0 = 1;                      // 启动定时器0
}

/**
 * 定时器0中断服务函数
 * 功能：实现1秒计时（20次50ms中断）
 *       同时处理分秒计时、跑马灯和交通灯三个功能
 */
void Timer0_ISR(void) interrupt 1
{
    static uchar blink_count = 0;  // 黄灯闪烁计数
    
    // 重装定时器初值
    TH0 = (65536 - 50000) / 256;
    TL0 = (65536 - 50000) % 256;
    
    // 功能1：分秒计时
    if(run_flag1)
    {
        timer1_count++;
        if(timer1_count >= TIMER1_SPEED)
        {
            timer1_count = 0;
            sec_count1++;
            if(sec_count1 > 59)
            {
                sec_count1 = 0;
                min_count1++;
                if(min_count1 > 59)
                {
                    min_count1 = 0;
                }
            }
            sec_ge1 = sec_count1 % 10;
            sec_shi1 = sec_count1 / 10;
            min_ge1 = min_count1 % 10;
            min_shi1 = min_count1 / 10;
        }
    }
    
    // 功能2：跑马灯
    if(run_flag2)
    {
        timer2_count++;
        if(timer2_count >= TIMER2_SPEED)
        {
            timer2_count = 0;
            sec_count2++;
            if(sec_count2 > 59)
            {
                sec_count2 = 0;
                min_count2++;
                if(min_count2 > 59)
                {
                    min_count2 = 0;
                }
            }
            sec_ge2 = sec_count2 % 10;
            sec_shi2 = sec_count2 / 10;
            min_ge2 = min_count2 % 10;
            min_shi2 = min_count2 / 10;
            
            led_index++;
            if(led_index > 5)
            {
                led_index = 0;
            }
        }
    }
    
    // 功能3：交通灯
    if(run_flag3)
    {
        traffic_count++;
        if(traffic_count >= TRAFFIC_SPEED)
        {
            traffic_count = 0;
            
            // 检查是否有紧急模式请求，优先处理
            if(emergency_request && !emergency_active && traffic_state < 7)
            {
                emergency_active = 1;
                emergency_request = 0;
                // 保存上一次的正常状态
                saved_state = saved_normal_state;
                saved_north = north_count;
                saved_east = east_count;
                if(saved_normal_state == 0 || saved_normal_state == 1)
                {
                    saved_east_green = 1;
                    saved_north_green = 0;
                }
                else
                {
                    saved_east_green = 0;
                    saved_north_green = 1;
                }
                traffic_state = 7;  // 进入紧急模式状态
                emergency_count = 5;  // 5秒紧急模式
            }
            else if(traffic_state == 7)  // 紧急模式
            {
                if(emergency_count == 0)
                {
                    // 紧急模式结束，恢复原有状态
                    traffic_state = 6;  // 先进入恢复状态
                }
                else
                {
                    // 显示倒计时（不更新north_ge/north_shi/east_ge/east_shi）
                    emergency_count--;
                }
            }
            else if(pedestrian_request && !pedestrian_active && traffic_state < 4)
            {
                pedestrian_active = 1;
                pedestrian_request = 0;
                // 保存上一次的正常状态
                saved_state = saved_normal_state;
                saved_north = north_count;
                saved_east = east_count;
                if(saved_normal_state == 0 || saved_normal_state == 1)
                {
                    saved_east_green = 1;
                    saved_north_green = 0;
                }
                else
                {
                    saved_east_green = 0;
                    saved_north_green = 1;
                }
                traffic_state = 4;
                pedestrian_count = 2;
            }
            else if(traffic_state == 4)
            {
                if(pedestrian_count == 0)
                {
                    traffic_state = 5;
                    pedestrian_count = 3;
                }
                else
                {
                    north_ge = pedestrian_count % 10;
                    north_shi = pedestrian_count / 10;
                    east_ge = 0;
                    east_shi = 0;
                    pedestrian_count--;
                }
            }
            else if(traffic_state == 5)
            {
                if(pedestrian_count == 0)
                {
                    traffic_state = 6;
                }
                else
                {
                    north_ge = pedestrian_count % 10;
                    north_shi = pedestrian_count / 10;
                    east_ge = 0;
                    east_shi = 0;
                    pedestrian_count--;
                }
            }
            else if(traffic_state == 6)
            {
                emergency_active = 0;  // 同时清零紧急模式标志
                pedestrian_active = 0;
                // 恢复到上一次的正常状态
                traffic_state = saved_state;
                north_count = saved_north;
                east_count = saved_east;
                north_ge = north_count % 10;
                north_shi = north_count / 10;
                east_ge = east_count % 10;
                east_shi = east_count / 10;
                north_count--;
                east_count--;
            }
            else  // 正常状态（0-3）
            {
                // 保存当前正常状态
                saved_normal_state = traffic_state;
                
                if(traffic_state == 0 && east_count == 0)
                {
                    traffic_state = 1;
                    east_count = 5;
                    north_count = 5;
                }
                else if(traffic_state == 1 && north_count == 0 && east_count == 0)
                {
                    traffic_state = 2;
                    east_count = 25;
                    north_count = 20;
                }
                else if(traffic_state == 2 && north_count == 0)
                {
                    traffic_state = 3;
                    east_count = 5;
                    north_count = 5;
                }
                else if(traffic_state == 3 && north_count == 0 && east_count == 0)
                {
                    traffic_state = 0;
                    east_count = 20;
                    north_count = 25;
                }
                
                north_ge = north_count % 10;
                north_shi = north_count / 10;
                east_ge = east_count % 10;
                east_shi = east_count / 10;
                
                north_count--;
                east_count--;
            }
        }
    }
    
    // 黄灯闪烁控制（每500ms翻转一次）
    if(run_flag3 && (traffic_state == 1 || traffic_state == 3))
    {
        blink_count++;
        if(blink_count >= 10)
        {
            blink_count = 0;
            traffic_blink = !traffic_blink;
        }
    }
}

/**
 * 毫秒级延时函数
 * @param x 延时毫秒数
 */
void DelayMs(uint x)
{
    uint i, j;
    for(i = x; i > 0; i--)
        for(j = 110; j > 0; j--);
}

/**
 * 数码管显示函数
 * 功能：动态扫描显示分十位、分个位、秒十位、秒个位
 *       根据display_mode选择显示哪个功能的计时
 */
void Display_Smg(void)
{
    uchar ms, mg, ss, sg;  // 临时变量存储要显示的数字
    
    // 根据显示模式选择要显示的数据
    if(display_mode == 0)
    {
        // 显示分秒计时（功能1）
        ms = min_shi1;
        mg = min_ge1;
        ss = sec_shi1;
        sg = sec_ge1;
    }
    else if(display_mode == 1)
    {
        // 显示跑马灯计时（功能2）
        ms = min_shi2;
        mg = min_ge2;
        ss = sec_shi2;
        sg = sec_ge2;
    }
    else
    {
        if(traffic_state == 7)  // 紧急模式
        {
            // 紧急模式显示倒计时（由于74LS47无法显示ER，显示倒计时数字）
            ms = 0;
            mg = emergency_count;  // 北个位显示倒计时
            ss = 0;
            sg = emergency_count;  // 东个位显示倒计时
        }
        else
        {
            // 显示交通灯倒计时（功能3）
            // 交换显示：东边倒计时→秒十位/秒个位，北边倒计时→分十位/分个位
            ms = north_shi; // 北十位
            mg = north_ge;  // 北个位
            ss = east_shi;  // 东十位
            sg = east_ge;   // 东个位
        }
    }
    
    // 动态扫描显示四个数码管
    if(scan_flag % 4 == 0)
    {
        P0 = 0x10 | bcd_map[ms];  // 显示分十位（P0.4=1）
    }
    else if(scan_flag % 4 == 1)
    {
        P0 = 0x20 | bcd_map[mg];  // 显示分个位（P0.5=1）
    }
    else if(scan_flag % 4 == 2)
    {
        P0 = 0x40 | bcd_map[ss];  // 显示秒十位（P0.6=1）
    }
    else
    {
        P0 = 0x80 | bcd_map[sg];  // 显示秒个位（P0.7=1）
    }
}

/**
 * LED控制函数
 * 功能：控制跑马灯
 */
void LED_Control(void)
{
    if(display_mode == 1)
    {
        P2 = (1 << led_index);  // 左移led_index位，点亮对应LED
    }
}

/**
 * 交通灯控制函数
 * 功能：控制东北两个路口的红、黄、绿三色灯
 * LED连接（正确的对应关系）：
 *   北边路口：P2.0（绿），P2.1（红），P2.2（黄）
 *   东边路口：P2.3（绿），P2.4（红），P2.5（黄）
 */
void Traffic_Control(void)
{
    if(display_mode == 2)
    {
        if(traffic_state == 7)  // 紧急模式：所有红绿灯全红
        {
            P2 = 0x12;  // P2.4=1(东红), P2.1=1(北红)
        }
        else if(traffic_state == 4)  // 行人黄灯（2秒）：两组灯同时亮黄灯
        {
            P2 = 0x24;  // P2.5=1(东黄), P2.2=1(北黄)
        }
        else if(traffic_state == 5)  // 行人交替红绿灯（3秒）：原来绿灯/黄灯变红灯，原来红灯变绿灯
        {
            if(saved_east_green && !saved_north_green)  // 原东绿灯/黄灯，北红灯 → 东红，北绿
            {
                P2 = 0x11;  // P2.4=1(东红), P2.0=1(北绿)
            }
            else  // 原东红灯，北绿灯/黄灯 → 东绿，北红
            {
                P2 = 0x0A;  // P2.3=1(东绿), P2.1=1(北红)
            }
        }
        else if(traffic_state == 6)  // 恢复状态：显示保存状态的灯色
        {
            if(saved_state == 0)
                P2 = 0x0A;
            else if(saved_state == 1)
            {
                if(traffic_blink)
                    P2 = 0x22;
                else
                    P2 = 0x02;
            }
            else if(saved_state == 2)
                P2 = 0x11;
            else if(saved_state == 3)
            {
                if(traffic_blink)
                    P2 = 0x14;
                else
                    P2 = 0x10;
            }
        }
        else if(traffic_state == 0)  // 东绿北红
        {
            P2 = 0x0A;  // P2.3=1(东绿), P2.1=1(北红)
        }
        else if(traffic_state == 1)  // 东黄北红（东黄闪烁）
        {
            if(traffic_blink)
            {
                P2 = 0x22;  // P2.5=1(东黄), P2.1=1(北红)
            }
            else
            {
                P2 = 0x02;  // P2.1=1(北红)
            }
        }
        else if(traffic_state == 2)  // 东红北绿
        {
            P2 = 0x11;  // P2.4=1(东红), P2.0=1(北绿)
        }
        else if(traffic_state == 3)  // 东红北黄（北黄闪烁）
        {
            if(traffic_blink)
            {
                P2 = 0x14;  // P2.4=1(东红), P2.2=1(北黄)
            }
            else
            {
                P2 = 0x10;  // P2.4=1(东红)
            }
        }
    }
}

/**
 * 按键扫描函数
 * 功能：处理按键按下事件，实现功能切换
 * 兼容性：交通灯模式下按键1-3不响应，按键4结束交通灯
 */
void Key_Scan(void)
{
    static uchar key1_old = 1;  // 按键1上一次状态
    static uchar key2_old = 1;  // 按键2上一次状态
    static uchar key3_old = 1;  // 按键3上一次状态
    static uchar key4_old = 1;  // 按键4上一次状态
    uchar key1_new, key2_new, key3_new, key4_new;  // 按键当前状态
    
    // 读取当前按键状态
    key1_new = KEY1;
    key2_new = KEY2;
    key3_new = KEY3;
    key4_new = KEY4;
    
    if(display_mode == 2)  // 交通灯模式
    {
        // 按键1：触发行人请求
        if(key1_old == 1 && key1_new == 0)
        {
            DelayMs(10);  // 消抖
            if(KEY1 == 0 && !pedestrian_active && !emergency_active)
            {
                pedestrian_request = 1;  // 置位行人请求标志
                while(!KEY1);  // 等待释放
            }
        }
        
        // 按键2：触发紧急模式
        if(key2_old == 1 && key2_new == 0)
        {
            DelayMs(10);  // 消抖
            if(KEY2 == 0 && !emergency_active)
            {
                emergency_request = 1;  // 置位紧急模式请求标志
                while(!KEY2);  // 等待释放
            }
        }
        
        // 按键4：结束交通灯并清零
        if(key4_old == 1 && key4_new == 0)
        {
            DelayMs(10);
            if(KEY4 == 0)
            {
                Stop_All();
                Reset_Traffic();
                while(!KEY4);
            }
        }
        // 按键3在交通灯模式下不响应
    }
    else  // 其他模式
    {
        // 按键1：分秒计时开始/结束
        if(key1_old == 1 && key1_new == 0)
        {
            DelayMs(10);
            if(KEY1 == 0)
            {
                if(run_flag2 || run_flag3)
                {
                    Stop_All();
                    Reset_Timer2();
                    Reset_Traffic();
                }
                if(!run_flag1 && min_count1 == 0 && sec_count1 == 0)
                {
                    Reset_Timer1();
                }
                run_flag1 = !run_flag1;
                display_mode = 0;
                while(!KEY1);
            }
        }
        
        // 按键2：跑马灯启动
        if(key2_old == 1 && key2_new == 0)
        {
            DelayMs(10);
            if(KEY2 == 0)
            {
                if(run_flag1 || run_flag3)
                {
                    Stop_All();
                    Reset_Timer1();
                    Reset_Traffic();
                }
                Reset_Timer2();
                run_flag2 = 1;
                display_mode = 1;
                while(!KEY2);
            }
        }
        
        // 按键3：跑马灯暂停
        if(key3_old == 1 && key3_new == 0)
        {
            DelayMs(10);
            if(KEY3 == 0)
            {
                run_flag2 = 0;
                display_mode = 1;
                while(!KEY3);
            }
        }
        
        // 按键4：交通灯
        if(key4_old == 1 && key4_new == 0)
        {
            DelayMs(10);
            if(KEY4 == 0)
            {
                if(run_flag1 || run_flag2)
                {
                    Stop_All();
                    Reset_Timer1();
                    Reset_Timer2();
                }
                Reset_Traffic();
                run_flag3 = 1;
                display_mode = 2;
                while(!KEY4);
            }
        }
    }
    
    // 更新按键状态
    key1_old = key1_new;
    key2_old = key2_new;
    key3_old = key3_new;
    key4_old = key4_new;
    
    DelayMs(10);
}
