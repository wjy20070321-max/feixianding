#include "stm32f4xx_hal.h"  // ? 改成 F4 的 HAL 头文件
#include "OLED_Font.h"       // 确保你的工程里有这个字模文件

/* ==========================================
   ? 修正引脚配置 (改成你实际接的 PB6/PB7)
   ========================================== */
#define OLED_W_SCL(x)		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, (GPIO_PinState)(x))
#define OLED_W_SDA(x)		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, (GPIO_PinState)(x))

/* ==========================================
   ? 修正引脚初始化 (PB6/PB7)
   ========================================== */
void OLED_I2C_Init(void)
{
    // 1. 使能 GPIOB 时钟
    __HAL_RCC_GPIOB_CLK_ENABLE();
	
    // 2. 配置 GPIO 结构体
	GPIO_InitTypeDef GPIO_InitStructure;
    
    // ? 改成 PB6 + PB7
 	GPIO_InitStructure.Pin = GPIO_PIN_6 | GPIO_PIN_7;
    
    // 模式：开漏输出 (I2C 必须用开漏)
	GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_OD;
    
    // 速度：高速
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
    
    // 上下拉：不上拉也不下拉 (OLED 模块通常自带上拉电阻)
    GPIO_InitStructure.Pull = GPIO_NOPULL;
    
    // 3. 初始化 GPIO
 	HAL_GPIO_Init(GPIOB, &GPIO_InitStructure);
	
    // 4. 初始化 I2C 总线：拉高 SCL 和 SDA，释放总线
	OLED_W_SCL(1);
	OLED_W_SDA(1);
}
/**
  * @brief  I2C开始信号
  */
void OLED_I2C_Start(void)
{
	OLED_W_SDA(1);
	OLED_W_SCL(1);
	OLED_W_SDA(0);
	OLED_W_SCL(0);
}

/**
  * @brief  I2C停止信号
  */
void OLED_I2C_Stop(void)
{
	OLED_W_SDA(0);
	OLED_W_SCL(1);
	OLED_W_SDA(1);
}

/**
  * @brief  I2C发送一个字节
  */
void OLED_I2C_SendByte(uint8_t Byte)
{
	uint8_t i;
	for (i = 0; i < 8; i++)
	{
		OLED_W_SDA(!!(Byte & (0x80 >> i)));
		OLED_W_SCL(1);
		OLED_W_SCL(0);
	}
	OLED_W_SCL(1);	// 额外的一个时钟，不处理应答信号
	OLED_W_SCL(0);
}

/**
  * @brief  OLED写命令
  */
void OLED_WriteCommand(uint8_t Command)
{
	OLED_I2C_Start();
	OLED_I2C_SendByte(0x78);		// OLED I2C 地址
	OLED_I2C_SendByte(0x00);		// 写命令标志
	OLED_I2C_SendByte(Command); 
	OLED_I2C_Stop();
}

/**
  * @brief  OLED写数据
  */
void OLED_WriteData(uint8_t Data)
{
	OLED_I2C_Start();
	OLED_I2C_SendByte(0x78);		// OLED I2C 地址
	OLED_I2C_SendByte(0x40);		// 写数据标志
	OLED_I2C_SendByte(Data);
	OLED_I2C_Stop();
}

/**
  * @brief  OLED设置光标位置
  * @param  Y 范围：0~7 (页地址)
  * @param  X 范围：0~127 (列地址)
  */
void OLED_SetCursor(uint8_t Y, uint8_t X)
{
	OLED_WriteCommand(0xB0 | Y);					//设置Y位置
	OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));	//设置X位置高4位
	OLED_WriteCommand(0x00 | (X & 0x0F));			//设置X位置低4位
}

/**
  * @brief  OLED清屏
  */
void OLED_Clear(void)
{  
	uint8_t i, j;
	for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);
		for(i = 0; i < 128; i++)
		{
			OLED_WriteData(0x00);
		}
	}
}

/**
  * @brief  OLED显示一个字符
  * @param  Line 行位置，范围：1~4 (对应 8行像素的 0,2,4,6 页)
  * @param  Column 列位置，范围：1~16
  * @param  Char 要显示的字符
  */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{      	
	uint8_t i;
	OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);		//设置光标位置在上半部分
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i]);			//显示上半部分内容
	}
	OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);	//设置光标位置在下半部分
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);		//显示下半部分内容
	}
}

/**
  * @brief  OLED显示字符串
  * @param  Line 起始行，范围：1~4
  * @param  Column 起始列，范围：1~16
  * @param  String 字符串指针
  */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i++)
	{
		OLED_ShowChar(Line, Column + i, String[i]);
	}
}

/**
  * @brief  OLED次方函数 (内部使用)
  */
uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

/**
  * @brief  OLED显示数字 (十进制，正数)
  */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED显示数字 (十进制，带符号数)
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
	uint8_t i;
	uint32_t Number1;
	if (Number >= 0)
	{
		OLED_ShowChar(Line, Column, '+');
		Number1 = Number;
	}
	else
	{
		OLED_ShowChar(Line, Column, '-');
		Number1 = -Number;
	}
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i + 1, Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED初始化
  */
void OLED_Init(void)
{
	uint32_t i, j;
	
    // 上电延时
	for (i = 0; i < 1000; i++)			
	{
		for (j = 0; j < 1000; j++);
	}
	
	OLED_I2C_Init();			// 端口初始化
	
	OLED_WriteCommand(0xAE);	// 关闭显示
	
	OLED_WriteCommand(0xD5);	// 设置显示时钟分频比/振荡器频率
	OLED_WriteCommand(0x80);
	
	OLED_WriteCommand(0xA8);	// 设置多路复用率
	OLED_WriteCommand(0x3F);
	
	OLED_WriteCommand(0xD3);	// 设置显示偏移
	OLED_WriteCommand(0x00);
	
	OLED_WriteCommand(0x40);	// 设置显示开始行
	
	OLED_WriteCommand(0xA1);	// 设置左右方向，0xA1正常
	
	OLED_WriteCommand(0xC8);	// 设置上下方向，0xC8正常

	OLED_WriteCommand(0xDA);	// 设置COM引脚硬件配置
	OLED_WriteCommand(0x12);
	
	OLED_WriteCommand(0x81);	// 设置对比度控制
	OLED_WriteCommand(0xCF);

	OLED_WriteCommand(0xD9);	// 设置预充电周期
	OLED_WriteCommand(0xF1);

	OLED_WriteCommand(0xDB);	// 设置VCOMH取消选择级别
	OLED_WriteCommand(0x30);

	OLED_WriteCommand(0xA4);	// 设置整个显示打开/关闭

	OLED_WriteCommand(0xA6);	// 设置正常/倒转显示

	OLED_WriteCommand(0x8D);	// 设置充电泵
	OLED_WriteCommand(0x14);

	OLED_WriteCommand(0xAF);	// 开启显示
		
	OLED_Clear();				// OLED清屏
}
