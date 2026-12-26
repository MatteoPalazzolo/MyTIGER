#include "MyLCD.h" 
#include "LPC17xx.h"
#include "AsciiLib.h"
#include "MySYSTICK.h"
// #include "MyGRAPHICS.h" /* TODO: would rather not include upper layers */

#define DISP_ORIENTATION  0  /* angle 0 or 90 */ 

#if  ( DISP_ORIENTATION == 90 ) || ( DISP_ORIENTATION == 270 )

#define  MAX_X  320
#define  MAX_Y  240   

#elif  ( DISP_ORIENTATION == 0 ) || ( DISP_ORIENTATION == 180 )

#define  MAX_X  240
#define  MAX_Y  320   

#endif

/* Private variables ---------------------------------------------------------*/
static uint8_t MyLCD_Code;

/* Private define ------------------------------------------------------------*/

/* LCD Interface */
#define PIN_EN		(1 << 19)
#define PIN_LE		(1 << 20)
#define PIN_DIR		(1 << 21)
#define PIN_CS    	(1 << 22)
#define PIN_RS		(1 << 23)
#define PIN_WR		(1 << 24)
#define PIN_RD		(1 << 25)   

#define MyLCD_EN(x)   ((x) ? (LPC_GPIO0->FIOSET = PIN_EN) : (LPC_GPIO0->FIOCLR = PIN_EN));
#define MyLCD_LE(x)   ((x) ? (LPC_GPIO0->FIOSET = PIN_LE) : (LPC_GPIO0->FIOCLR = PIN_LE));
#define MyLCD_DIR(x)  ((x) ? (LPC_GPIO0->FIOSET = PIN_DIR) : (LPC_GPIO0->FIOCLR = PIN_DIR));
#define MyLCD_CS(x)   ((x) ? (LPC_GPIO0->FIOSET = PIN_CS) : (LPC_GPIO0->FIOCLR = PIN_CS));
#define MyLCD_RS(x)   ((x) ? (LPC_GPIO0->FIOSET = PIN_RS) : (LPC_GPIO0->FIOCLR = PIN_RS));
#define MyLCD_WR(x)   ((x) ? (LPC_GPIO0->FIOSET = PIN_WR) : (LPC_GPIO0->FIOCLR = PIN_WR));
#define MyLCD_RD(x)   ((x) ? (LPC_GPIO0->FIOSET = PIN_RD) : (LPC_GPIO0->FIOCLR = PIN_RD));

#define  ILI9320    0  /* 0x9320 */
#define  ILI9325    1  /* 0x9325 */
#define  ILI9328    2  /* 0x9328 */
#define  ILI9331    3  /* 0x9331 */
#define  SSD1298    4  /* 0x8999 */
#define  SSD1289    5  /* 0x8989 */
#define  ST7781     6  /* 0x7783 */
#define  LGDP4531   7  /* 0x4531 */
#define  SPFD5408B  8  /* 0x5408 */
#define  R61505U    9  /* 0x1505 0x0505 */
#define  HX8346A		10 /* 0x0046 */  
#define  HX8347D    11 /* 0x0047 */
#define  HX8347A    12 /* 0x0047 */	
#define  LGDP4535   13 /* 0x4535 */  
#define  SSD2119    14 /* 3.5 LCD 0x9919 */

/*******************************************************************************
* Function Name  : Lcd_Configuration
* Description    : Configures LCD Control lines
* Input          : None
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static void MyLCD_Configuration(void)
{
	/* Configure the LCD Control pins */
	
	/* EN = P0.19 , LE = P0.20 , DIR = P0.21 , CS = P0.22 , RS = P0.23 , RS = P0.23 */
	/* RS = P0.23 , WR = P0.24 , RD = P0.25 , DB[0.7] = P2.0...P2.7 , DB[8.15]= P2.0...P2.7 */  
	LPC_GPIO0->FIODIR   |= 0x03f80000;
	LPC_GPIO0->FIOSET    = 0x03f80000;
}

/*******************************************************************************
* Function Name  : MyLCD_Send
* Description    : LCDд����
* Input          : - byte: byte to be sent
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) void MyLCD_Send (uint16_t byte) 
{
	LPC_GPIO2->FIODIR |= 0xFF;          /* P2.0...P2.7 Output */
	MyLCD_DIR(1)		   				    				/* Interface A->B */
	MyLCD_EN(0)	                        	/* Enable 2A->2B */
	LPC_GPIO2->FIOPIN =  byte;          /* Write D0..D7 */
	MyLCD_LE(1)                         
	MyLCD_LE(0)														/* latch D0..D7	*/
	LPC_GPIO2->FIOPIN =  byte >> 8;     /* Write D8..D15 */
}

/*******************************************************************************
* Function Name  : wait_delay
* Description    : Delay Time
* Input          : - nCount: Delay Time
* Output         : None
* Return         : None
* Return         : None
* Attention		 : None 
*******************************************************************************/
static void wait_delay(volatile int count)
{
#ifndef SIMULATOR
	while(count--);
#else
	(void)count;
#endif
}

/*******************************************************************************
* Function Name  : MyLCD_Read
* Description    : LCD������
* Input          : - byte: byte to be read
* Output         : None
* Return         : ���ض�ȡ��������
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) uint16_t MyLCD_Read (void) 
{
	uint16_t value;
	
	LPC_GPIO2->FIODIR &= ~(0xFF);              /* P2.0...P2.7 Input */
	MyLCD_DIR(0);		   				           				 /* Interface B->A */
	MyLCD_EN(0);	                               /* Enable 2B->2A */
	wait_delay(30);							   						 /* delay some times */
	value = LPC_GPIO2->FIOPIN0;                /* Read D8..D15 */
	MyLCD_EN(1);	                               /* Enable 1B->1A */
	wait_delay(30);							   						 /* delay some times */
	value = (value << 8) | LPC_GPIO2->FIOPIN0; /* Read D0..D7 */
	MyLCD_DIR(1);
	return  value;
}

/*******************************************************************************
* Function Name  : MyLCD_WriteIndex
* Description    : LCDд�Ĵ�����ַ
* Input          : - index: �Ĵ�����ַ
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) void MyLCD_WriteIndex(uint16_t index)
{
	MyLCD_CS(0);
	MyLCD_RS(0);
	MyLCD_RD(1);
	MyLCD_Send( index ); 
	wait_delay(22);	
	MyLCD_WR(0);  
	wait_delay(1);
	MyLCD_WR(1);
	MyLCD_CS(1);
}

/*******************************************************************************
* Function Name  : MyLCD_WriteData
* Description    : LCDд�Ĵ�������
* Input          : - index: �Ĵ�������
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) void MyLCD_WriteData(uint16_t data)
{				
	MyLCD_CS(0);
	MyLCD_RS(1);   
	MyLCD_Send( data );
	MyLCD_WR(0);     
	wait_delay(1);
	MyLCD_WR(1);
	MyLCD_CS(1);
}

/*******************************************************************************
* Function Name  : MyLCD_ReadData
* Description    : ��ȡ����������
* Input          : None
* Output         : None
* Return         : ���ض�ȡ��������
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) uint16_t MyLCD_ReadData(void)
{ 
	uint16_t value;
	
	MyLCD_CS(0);
	MyLCD_RS(1);
	MyLCD_WR(1);
	MyLCD_RD(0);
	value = MyLCD_Read();
	
	MyLCD_RD(1);
	MyLCD_CS(1);
	
	return value;
}

/*******************************************************************************
* Function Name  : MyLCD_WriteReg
* Description    : Writes to the selected LCD register.
* Input          : - MyLCD_Reg: address of the selected register.
*                  - MyLCD_RegValue: value to write to the selected register.
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) void MyLCD_WriteReg(uint16_t MyLCD_Reg,uint16_t MyLCD_RegValue)
{ 
	/* Write 16-bit Index, then Write Reg */  
	MyLCD_WriteIndex(MyLCD_Reg);         
	/* Write 16-bit Reg */
	MyLCD_WriteData(MyLCD_RegValue);  
}

/*******************************************************************************
* Function Name  : MyLCD_WriteReg
* Description    : Reads the selected LCD Register.
* Input          : None
* Output         : None
* Return         : LCD Register Value.
* Attention		 : None
*******************************************************************************/
static __attribute__((always_inline)) uint16_t MyLCD_ReadReg(uint16_t MyLCD_Reg)
{
	uint16_t MyLCD_RAM;
	
	/* Write 16-bit Index (then Read Reg) */
	MyLCD_WriteIndex(MyLCD_Reg);
	/* Read 16-bit Reg */
	MyLCD_RAM = MyLCD_ReadData();      	
	return MyLCD_RAM;
}

/*******************************************************************************
* Function Name  : MyLCD_SetCursor
* Description    : Sets the cursor position.
* Input          : - Xpos: specifies the X position.
*                  - Ypos: specifies the Y position. 
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
static void MyLCD_SetCursor(uint16_t Xpos,uint16_t Ypos)
{
    #if  ( DISP_ORIENTATION == 90 ) || ( DISP_ORIENTATION == 270 )
	
 	uint16_t temp = Xpos;

			 Xpos = Ypos;
			 Ypos = ( MAX_X - 1 ) - temp;  

	#elif  ( DISP_ORIENTATION == 0 ) || ( DISP_ORIENTATION == 180 )
		
	#endif

  switch( MyLCD_Code )
  {
     default:		 /* 0x9320 0x9325 0x9328 0x9331 0x5408 0x1505 0x0505 0x7783 0x4531 0x4535 */
          MyLCD_WriteReg(0x0020, Xpos );     
          MyLCD_WriteReg(0x0021, Ypos );     
	      break; 

     case SSD1298: 	 /* 0x8999 */
     case SSD1289:   /* 0x8989 */
	      MyLCD_WriteReg(0x004e, Xpos );      
          MyLCD_WriteReg(0x004f, Ypos );          
	      break;  

     case HX8346A: 	 /* 0x0046 */
     case HX8347A: 	 /* 0x0047 */
     case HX8347D: 	 /* 0x0047 */
	      MyLCD_WriteReg(0x02, Xpos>>8 );                                                  
	      MyLCD_WriteReg(0x03, Xpos );  

	      MyLCD_WriteReg(0x06, Ypos>>8 );                           
	      MyLCD_WriteReg(0x07, Ypos );    
	
	      break;     
     case SSD2119:	 /* 3.5 LCD 0x9919 */
	      break; 
  }
}

static void lcd_init_wait_ms(MySYSTICK_handle_t *handle, uint32_t ms)
{
#ifndef SIMULATOR
	MySYSTICK_wait(handle, ms, MYLIB_MILLISECONDS);
#else
	(void)handle;
	(void)ms;
#endif
}

/*******************************************************************************
* Function Name  : MyLCD_Initializtion
* Description    : Initialize TFT Controller.
* Input          : None
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
void MyLCD_init(void)
{
	uint16_t DeviceCode;
	
	MyLCD_Configuration();
	
	MySYSTICK_handle_t *systick_handle = MySYSTICK_get_handle();
	lcd_init_wait_ms(systick_handle, 100);
	DeviceCode = MyLCD_ReadReg(0x0000);		/* ��ȡ��ID	*/	
	
	if( DeviceCode == 0x9325 || DeviceCode == 0x9328 )	
	{
		MyLCD_Code = ILI9325;
		MyLCD_WriteReg(0x00e7,0x0010);      
		MyLCD_WriteReg(0x0000,0x0001);  	/* start internal osc */
		MyLCD_WriteReg(0x0001,0x0100);     
		MyLCD_WriteReg(0x0002,0x0700); 	/* power on sequence */
		MyLCD_WriteReg(0x0003,(1<<12)|(1<<5)|(1<<4)|(0<<3) ); 	/* importance */
		MyLCD_WriteReg(0x0004,0x0000);                                   
		MyLCD_WriteReg(0x0008,0x0207);	           
		MyLCD_WriteReg(0x0009,0x0000);         
		MyLCD_WriteReg(0x000a,0x0000); 	/* display setting */        
		MyLCD_WriteReg(0x000c,0x0001);	/* display setting */        
		MyLCD_WriteReg(0x000d,0x0000); 			        
		MyLCD_WriteReg(0x000f,0x0000);
		/* Power On sequence */
		MyLCD_WriteReg(0x0010,0x0000);   
		MyLCD_WriteReg(0x0011,0x0007);
		MyLCD_WriteReg(0x0012,0x0000);                                                                 
		MyLCD_WriteReg(0x0013,0x0000);                 
		lcd_init_wait_ms(systick_handle, 50);		
		MyLCD_WriteReg(0x0010,0x1590);   
		MyLCD_WriteReg(0x0011,0x0227);
		lcd_init_wait_ms(systick_handle, 50);		
		MyLCD_WriteReg(0x0012,0x009c);                  
		lcd_init_wait_ms(systick_handle, 50);		
		MyLCD_WriteReg(0x0013,0x1900);   
		MyLCD_WriteReg(0x0029,0x0023);
		MyLCD_WriteReg(0x002b,0x000e);
		lcd_init_wait_ms(systick_handle, 50);		
		MyLCD_WriteReg(0x0020,0x0000);                                                            
		MyLCD_WriteReg(0x0021,0x0000);           
		lcd_init_wait_ms(systick_handle, 50);		
		MyLCD_WriteReg(0x0030,0x0007); 
		MyLCD_WriteReg(0x0031,0x0707);   
		MyLCD_WriteReg(0x0032,0x0006);
		MyLCD_WriteReg(0x0035,0x0704);
		MyLCD_WriteReg(0x0036,0x1f04); 
		MyLCD_WriteReg(0x0037,0x0004);
		MyLCD_WriteReg(0x0038,0x0000);        
		MyLCD_WriteReg(0x0039,0x0706);     
		MyLCD_WriteReg(0x003c,0x0701);
		MyLCD_WriteReg(0x003d,0x000f);
		lcd_init_wait_ms(systick_handle, 50);		
		MyLCD_WriteReg(0x0050,0x0000);        
		MyLCD_WriteReg(0x0051,0x00ef);   
		MyLCD_WriteReg(0x0052,0x0000);     
		MyLCD_WriteReg(0x0053,0x013f);
		MyLCD_WriteReg(0x0060,0xa700);        
		MyLCD_WriteReg(0x0061,0x0001); 
		MyLCD_WriteReg(0x006a,0x0000);
		MyLCD_WriteReg(0x0080,0x0000);
		MyLCD_WriteReg(0x0081,0x0000);
		MyLCD_WriteReg(0x0082,0x0000);
		MyLCD_WriteReg(0x0083,0x0000);
		MyLCD_WriteReg(0x0084,0x0000);
		MyLCD_WriteReg(0x0085,0x0000);
		  
		MyLCD_WriteReg(0x0090,0x0010);     
		MyLCD_WriteReg(0x0092,0x0000);  
		MyLCD_WriteReg(0x0093,0x0003);
		MyLCD_WriteReg(0x0095,0x0110);
		MyLCD_WriteReg(0x0097,0x0000);        
		MyLCD_WriteReg(0x0098,0x0000);  
		/* display on sequence */    
		MyLCD_WriteReg(0x0007,0x0133);
		
		MyLCD_WriteReg(0x0020,0x0000);  /* ����ַ0 */                                                          
		MyLCD_WriteReg(0x0021,0x0000);  /* ����ַ0 */     
	}

    lcd_init_wait_ms(systick_handle, 50);	
}

/*******************************************************************************
* Function Name  : MyLCD_Clear
* Description    : ����Ļ����ָ������ɫ��������������� 0xffff
* Input          : - Color: Screen Color
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
void MyLCD_Clear(uint16_t Color)
{
	uint32_t index;
	
	if( MyLCD_Code == HX8347D || MyLCD_Code == HX8347A )
	{
		MyLCD_WriteReg(0x02,0x00);                                                  
		MyLCD_WriteReg(0x03,0x00);  
		                
		MyLCD_WriteReg(0x04,0x00);                           
		MyLCD_WriteReg(0x05,0xEF);  
		                 
		MyLCD_WriteReg(0x06,0x00);                           
		MyLCD_WriteReg(0x07,0x00);    
		               
		MyLCD_WriteReg(0x08,0x01);                           
		MyLCD_WriteReg(0x09,0x3F);     
	}
	else
	{	
		MyLCD_SetCursor(0,0); 
	}	

	MyLCD_WriteIndex(0x0022);
	for( index = 0; index < MAX_X * MAX_Y; index++ )
	{
		MyLCD_WriteData(Color);
	}
}

void MyLCD_Clear_HH(uint16_t Color1, uint16_t Color2)
{
	uint32_t index;
	
	if( MyLCD_Code == HX8347D || MyLCD_Code == HX8347A )
	{
		MyLCD_WriteReg(0x02,0x00);                                                  
		MyLCD_WriteReg(0x03,0x00);  
		                
		MyLCD_WriteReg(0x04,0x00);                           
		MyLCD_WriteReg(0x05,0xEF);  
		                 
		MyLCD_WriteReg(0x06,0x00);                           
		MyLCD_WriteReg(0x07,0x00);    
		               
		MyLCD_WriteReg(0x08,0x01);                           
		MyLCD_WriteReg(0x09,0x3F);     
	}
	else
	{	
		MyLCD_SetCursor(0,0); 
	}	

	MyLCD_WriteIndex(0x0022);
	for( index = 0; index < MAX_X * MAX_Y/2; index++ )
	{
		MyLCD_WriteData(Color1);
	}
	for( index = 0; index < MAX_X * MAX_Y/2; index++ )
	{
		MyLCD_WriteData(Color2);
	}
}


/******************************************************************************
* Function Name  : MyLCD_BGR2RGB
* Description    : RRRRRGGGGGGBBBBB ��Ϊ BBBBBGGGGGGRRRRR ��ʽ
* Input          : - color: BRG ��ɫֵ  
* Output         : None
* Return         : RGB ��ɫֵ
* Attention		 : �ڲ���������
*******************************************************************************/
static uint16_t MyLCD_BGR2RGB(uint16_t color)
{
	uint16_t  r, g, b, rgb;
	
	b = ( color>>0 )  & 0x1f;
	g = ( color>>5 )  & 0x3f;
	r = ( color>>11 ) & 0x1f;
	
	rgb =  (b<<11) + (g<<5) + (r<<0);
	
	return( rgb );
}

/******************************************************************************
* Function Name  : MyLCD_GetPoint
* Description    : ��ȡָ���������ɫֵ
* Input          : - Xpos: Row Coordinate
*                  - Xpos: Line Coordinate 
* Output         : None
* Return         : Screen Color
* Attention		 : None
*******************************************************************************/
uint16_t MyLCD_GetPoint(uint16_t Xpos,uint16_t Ypos)
{
	uint16_t dummy;
	
	MyLCD_SetCursor(Xpos,Ypos);
	MyLCD_WriteIndex(0x0022);  
	
	switch( MyLCD_Code )
	{
		case ST7781:
		case LGDP4531:
		case LGDP4535:
		case SSD1289:
		case SSD1298:
             dummy = MyLCD_ReadData();   /* Empty read */
             dummy = MyLCD_ReadData(); 	
 		     return  dummy;	      
	    case HX8347A:
	    case HX8347D:
             {
		        uint8_t red,green,blue;
				
				dummy = MyLCD_ReadData();   /* Empty read */

		        red = MyLCD_ReadData() >> 3; 
                green = MyLCD_ReadData() >> 2; 
                blue = MyLCD_ReadData() >> 3; 
                dummy = (uint16_t) ( ( red<<11 ) | ( green << 5 ) | blue ); 
		     }	
	         return  dummy;

        default:	/* 0x9320 0x9325 0x9328 0x9331 0x5408 0x1505 0x0505 0x9919 */
             dummy = MyLCD_ReadData();   /* Empty read */
             dummy = MyLCD_ReadData(); 	
 		     return  MyLCD_BGR2RGB( dummy );
	}
}

/******************************************************************************
* Function Name  : MyLCD_draw_point
* Description    : ��ָ�����껭��
* Input          : - Xpos: Row Coordinate
*                  - Ypos: Line Coordinate 
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
void MyLCD_draw_point(int32_t x, int32_t y, uint16_t color)
{
	if( x >= MAX_X || y >= MAX_Y ) return;
	MyLCD_SetCursor(x, y);
	MyLCD_WriteReg(0x0022, color);
}

/******************************************************************************
* Function Name  : MyLCD_PutChar
* Description    : ��Lcd��������λ����ʾһ���ַ�
* Input          : 	- Xpos: ˮƽ���� 
*                  	- Ypos: ��ֱ����  
*				   					- ASCI: ��ʾ���ַ�
*				   					- charColor: �ַ���ɫ   
*				   					- bkColor: ������ɫ 
* Output         : None
* Return         : None
* Attention		 : None
*******************************************************************************/
void MyLCD_PutChar(uint16_t Xpos, uint16_t Ypos, char ASCI,
                 uint16_t charColor, uint16_t bkColor)
{
    uint16_t i, j;
    uint8_t buffer[16], tmp_char;

    GetASCIICode(buffer, (uint8_t)ASCI);

    for (i = 0u; i < 16u; i++)
    {
        if ((uint32_t)Ypos + i >= MAX_Y)
        {
            break;
        }

        tmp_char = buffer[i];

        for (j = 0u; j < 8u; j++)
        {
            if ((uint32_t)Xpos + j >= MAX_X)
            {
                break;
            }

            if (((tmp_char >> (7u - j)) & 0x01u) == 0x01u)
            {
#ifdef MYGRAPHICS_TRANSPARENT
                if (charColor == MYGRAPHICS_TRANSPARENT)
                {
                    continue;
                }
#endif
                MyLCD_draw_point((uint16_t)(Xpos + j), (uint16_t)(Ypos + i), charColor);
            }
            else
            {
#ifdef MYGRAPHICS_TRANSPARENT
                if (bkColor == MYGRAPHICS_TRANSPARENT)
                {
                    continue;
                }
#endif
                MyLCD_draw_point((uint16_t)(Xpos + j), (uint16_t)(Ypos + i), bkColor);
            }
        }
    }
}

/******************************************************************************
* Function Name  : MyLCD_DrawLine
* Description    : Bresenham's line algorithm
* Input          : 	- x1: A��������
*                  	- y1: A�������� 
*				   					- x2: B��������
*				   					- y2: B�������� 
*				   					- color: ����ɫ
* Output         : None
* Return         : None
* Attention		 	 : None
*******************************************************************************/	 
void MyLCD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
#ifdef MYGRAPHICS_TRANSPARENT
		if (color == MYGRAPHICS_TRANSPARENT) return;
#endif
	
    short dx, dy;
    short temp;

    if (x0 > x1)
    {
        temp = x1;
        x1 = x0;
        x0 = temp;
    }
    if (y0 > y1)
    {
        temp = y1;
        y1 = y0;
        y0 = temp;
    }

    dx = x1 - x0;
    dy = y1 - y0;

    /* Linea verticale */
    if (dx == 0)
    {
        do
        {
            MyLCD_draw_point(x0, y0, color);
            y0++;
        } while (y1 >= y0);
        return;
    }

    /* Linea orizzontale */
    if (dy == 0)
    {
        uint16_t count = x1 - x0 + 1;
        MyLCD_SetCursor(x0, y0);
        MyLCD_WriteIndex(0x0022);
        while (count--)
        {
            MyLCD_WriteData(color);
        }
        return;
    }

    /* Algoritmo di Bresenham */
    if (dx > dy)
    {
        temp = 2 * dy - dx;
        while (x0 != x1)
        {
            MyLCD_draw_point(x0, y0, color);
            x0++;
            if (temp > 0)
            {
                y0++;
                temp += 2 * dy - 2 * dx;
            }
            else
            {
                temp += 2 * dy;
            }
        }
        MyLCD_draw_point(x0, y0, color);
    }
    else
    {
        temp = 2 * dx - dy;
        while (y0 != y1)
        {
            MyLCD_draw_point(x0, y0, color);
            y0++;
            if (temp > 0)
            {
                x0++;
                temp += 2 * dy - 2 * dx;
            }
            else
            {
                temp += 2 * dy;
            }
        }
        MyLCD_draw_point(x0, y0, color);
    }
}

/******************************************************************************
* MySTUFF (Ignora DISP_ORIENTATION)
*******************************************************************************/

#ifndef SIMULATOR
static void MyLCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    if (x1 >= MAX_X) x1 = MAX_X - 1;
    if (y1 >= MAX_Y) y1 = MAX_Y - 1;
    if (x0 > x1 || y0 > y1) return;

    if (MyLCD_Code == HX8347D || MyLCD_Code == HX8347A)
    {
        MyLCD_WriteReg(0x02, x0 >> 8);
        MyLCD_WriteReg(0x03, x0 & 0xFF);
        MyLCD_WriteReg(0x04, x1 >> 8);
        MyLCD_WriteReg(0x05, x1 & 0xFF);
        MyLCD_WriteReg(0x06, y0 >> 8);
        MyLCD_WriteReg(0x07, y0 & 0xFF);
        MyLCD_WriteReg(0x08, y1 >> 8);
        MyLCD_WriteReg(0x09, y1 & 0xFF);
    }
    else if (MyLCD_Code == SSD1289 || MyLCD_Code == SSD1298)
    {
        MyLCD_WriteReg(0x0044, (x1 << 8) | x0);
        MyLCD_WriteReg(0x0045, y0);
        MyLCD_WriteReg(0x0046, y1);
    }
    else /* ILI9325, ILI9328, ILI9320, SPFD5408B, ecc. */
    {
        MyLCD_WriteReg(0x0050, x0);
        MyLCD_WriteReg(0x0051, x1);
        MyLCD_WriteReg(0x0052, y0);
        MyLCD_WriteReg(0x0053, y1);
    }
}
#endif

void MyLCD_draw_rect(int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color)
{

#ifdef MYGRAPHICS_TRANSPARENT
		if (color == MYGRAPHICS_TRANSPARENT) return;
#endif
	
#ifdef SIMULATOR
    uint16_t i, j;
#else
    uint32_t i, total;
#endif

    if (w == 0 || h == 0 || x >= MAX_X || y >= MAX_Y)
    {
        return;
    }
    if (w > MAX_X - x) w = MAX_X - x;
    if (h > MAX_Y - y) h = MAX_Y - y;

#ifdef SIMULATOR
    for (j = 0; j < h; j++)
    {
        MyLCD_SetCursor(x, y + j);
        MyLCD_WriteIndex(0x0022);
        for (i = 0; i < w; i++)
        {
            MyLCD_WriteData(color);
        }
    }
#else
    MyLCD_SetWindow(x, y, x + w - 1, y + h - 1);
    MyLCD_SetCursor(x, y);
    MyLCD_WriteIndex(0x0022);

    total = (uint32_t)w * h;
    for (i = 0; i < total; i++)
    {
        MyLCD_WriteData(color);
    }

    if (!(x == 0 && y == 0 && w == MAX_X && h == MAX_Y))
    {
        MyLCD_SetWindow(0, 0, MAX_X - 1, MAX_Y - 1);
    }
#endif
}

void MyLCD_draw_sprite(int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *buffer, int32_t stride)
{
    uint16_t row, col;
    uint8_t in_stream;

    if (buffer == NULL || w == 0u || h == 0u || stride < w)
    {
        return;
    }

    if (x >= MAX_X || y >= MAX_Y)
    {
        return;
    }

    /* Difensivo: il chiamante dovrebbe passare coordinate gia' clippate */
    if (w > (uint16_t)(MAX_X - x))
    {
        w = (uint16_t)(MAX_X - x);
    }
    if (h > (uint16_t)(MAX_Y - y))
    {
        h = (uint16_t)(MAX_Y - y);
    }

#ifdef SIMULATOR
    for (row = 0u; row < h; row++)
    {
        const uint16_t *row_ptr = &buffer[(uint32_t)row * stride];
        uint16_t py = (uint16_t)(y + row);
        in_stream = 0u;

        for (col = 0u; col < w; col++)
        {
            uint16_t color = row_ptr[col];

#ifdef MYGRAPHICS_TRANSPARENT
            if (color == MYGRAPHICS_TRANSPARENT)
            {
                in_stream = 0u;
                continue;
            }
#endif
            if (!in_stream)
            {
                MyLCD_SetCursor((uint16_t)(x + col), py);
                MyLCD_WriteIndex(0x0022);
                in_stream = 1u;
            }
            MyLCD_WriteData(color);
        }
    }
#else
    in_stream = 0u;
    MyLCD_SetWindow(x, y, x + w - 1u, y + h - 1u);

    for (row = 0u; row < h; row++)
    {
        const uint16_t *row_ptr = &buffer[(uint32_t)row * stride];
        uint16_t py = (uint16_t)(y + row);

        for (col = 0u; col < w; col++)
        {
            uint16_t color = row_ptr[col];

#ifdef MYGRAPHICS_TRANSPARENT
            if (color == MYGRAPHICS_TRANSPARENT)
            {
                in_stream = 0u;
                continue;
            }
#endif
            if (!in_stream)
            {
                MyLCD_SetCursor((uint16_t)(x + col), py);
                MyLCD_WriteIndex(0x0022);
                in_stream = 1u;
            }
            MyLCD_WriteData(color);
        }
    }

    if (!(x == 0u && y == 0u && w == MAX_X && h == MAX_Y))
    {
        MyLCD_SetWindow(0u, 0u, MAX_X - 1u, MAX_Y - 1u);
    }
#endif
}

uint16_t MyLCD_get_width(void)
{
    return (uint16_t)MAX_X;
}

uint16_t MyLCD_get_height(void)
{
    return (uint16_t)MAX_Y;
}

/*********************************************************************************************************
      END FILE
*********************************************************************************************************/
