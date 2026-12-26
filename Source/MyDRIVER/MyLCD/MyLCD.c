#include "MyLCD.h" 
#include "LPC17xx.h"
#include "MySYSTICK.h"
#include <assert.h>

static uint8_t MyLCD_Code;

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
#define  HX8346A	10 /* 0x0046 */  
#define  HX8347D    11 /* 0x0047 */
#define  HX8347A    12 /* 0x0047 */	
#define  LGDP4535   13 /* 0x4535 */  
#define  SSD2119    14 /* 3.5 LCD 0x9919 */

/*********************************
  Static
*********************************/

static void MyLCD_Configuration(void)
{
	/* Configure the LCD Control pins */
	
	/* EN = P0.19 , LE = P0.20 , DIR = P0.21 , CS = P0.22 , RS = P0.23 , RS = P0.23 */
	/* RS = P0.23 , WR = P0.24 , RD = P0.25 , DB[0.7] = P2.0...P2.7 , DB[8.15]= P2.0...P2.7 */  
	LPC_GPIO0->FIODIR   |= 0x03f80000;
	LPC_GPIO0->FIOSET    = 0x03f80000;
}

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

static void wait_delay(volatile int count)
{
#ifndef SIMULATOR
	while(count--);
#else
	(void)count;
#endif
}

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

static __attribute__((always_inline)) void MyLCD_WriteReg(uint16_t MyLCD_Reg,uint16_t MyLCD_RegValue)
{ 
	/* Write 16-bit Index, then Write Reg */  
	MyLCD_WriteIndex(MyLCD_Reg);         
	/* Write 16-bit Reg */
	MyLCD_WriteData(MyLCD_RegValue);  
}

static __attribute__((always_inline)) uint16_t MyLCD_ReadReg(uint16_t MyLCD_Reg)
{
	uint16_t MyLCD_RAM;
	
	/* Write 16-bit Index (then Read Reg) */
	MyLCD_WriteIndex(MyLCD_Reg);
	/* Read 16-bit Reg */
	MyLCD_RAM = MyLCD_ReadData();      	
	return MyLCD_RAM;
}

static void MyLCD_SetCursor(uint16_t Xpos,uint16_t Ypos)
{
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


/*********************************
  Public
*********************************/

void MyLCD_init(void)
{
	uint16_t DeviceCode;
	
	MyLCD_Configuration();
	
	MySYSTICK_handle_t *systick_handle = MySYSTICK_get_handle();
	lcd_init_wait_ms(systick_handle, 100);
	DeviceCode = MyLCD_ReadReg(0x0000);
	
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
		
		MyLCD_WriteReg(0x0020,0x0000);                                                          
		MyLCD_WriteReg(0x0021,0x0000);
	}

    lcd_init_wait_ms(systick_handle, 50);	
}

/* SIMULATOR workaround: Keil/emulatore non modella l'auto-incremento di
 * SetWindow (0x50-0x53 / 0x44-0x46); sul chip reale usiamo window + burst
 * in GRAM, nel simulatore riposizioniamo il cursore riga per riga. */
#ifndef SIMULATOR
static void MyLCD_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    assert(x0 <= x1 && y0 <= y1);
    assert(x1 < MYLCD_SCREEN_WIDTH && y1 < MYLCD_SCREEN_HEIGHT);

    if (MyLCD_Code == HX8347D || MyLCD_Code == HX8347A)
    {
        MyLCD_WriteReg(0x02u, x0 >> 8);
        MyLCD_WriteReg(0x03u, x0 & 0xFFu);
        MyLCD_WriteReg(0x04u, x1 >> 8);
        MyLCD_WriteReg(0x05u, x1 & 0xFFu);
        MyLCD_WriteReg(0x06u, y0 >> 8);
        MyLCD_WriteReg(0x07u, y0 & 0xFFu);
        MyLCD_WriteReg(0x08u, y1 >> 8);
        MyLCD_WriteReg(0x09u, y1 & 0xFFu);
    }
    else if (MyLCD_Code == SSD1289 || MyLCD_Code == SSD1298)
    {
        MyLCD_WriteReg(0x0044u, (uint16_t)((x1 << 8) | x0));
        MyLCD_WriteReg(0x0045u, y0);
        MyLCD_WriteReg(0x0046u, y1);
    }
    else /* ILI9325, ILI9328, ILI9320, SPFD5408B, ecc. */
    {
        MyLCD_WriteReg(0x0050u, x0);
        MyLCD_WriteReg(0x0051u, x1);
        MyLCD_WriteReg(0x0052u, y0);
        MyLCD_WriteReg(0x0053u, y1);
    }
}
#endif

void MyLCD_draw_point(int32_t x, int32_t y, uint16_t color)
{
    assert(x >= 0 && y >= 0 && x < MYLCD_SCREEN_WIDTH && y < MYLCD_SCREEN_HEIGHT);

    MyLCD_SetCursor((uint16_t)x, (uint16_t)y);
    MyLCD_WriteReg(0x0022, color);
}

void MyLCD_draw_rect(int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color)
{
    assert(w > 0u && h > 0u);
    assert(x >= 0 && y >= 0 && (uint32_t)x + w <= MYLCD_SCREEN_WIDTH && (uint32_t)y + h <= MYLCD_SCREEN_HEIGHT);

    uint16_t ux = (uint16_t)x;
    uint16_t uy = (uint16_t)y;

#ifndef SIMULATOR
    /* Hardware window + burst (SIMULATOR non emula la finestra GRAM). */
    MyLCD_SetWindow(ux, uy, ux + w - 1u, uy + h - 1u);
    MyLCD_SetCursor(ux, uy);
    MyLCD_WriteIndex(0x0022);

    uint32_t total = (uint32_t)w * h;
    for (uint32_t i = 0u; i < total; i++)
    {
        MyLCD_WriteData(color);
    }

    if (!(ux == 0u && uy == 0u && w == MYLCD_SCREEN_WIDTH && h == MYLCD_SCREEN_HEIGHT))
    {
        MyLCD_SetWindow(0u, 0u, MYLCD_SCREEN_WIDTH - 1u, MYLCD_SCREEN_HEIGHT - 1u);
    }
#else
    for (uint16_t j = 0u; j < h; j++)
    {
        MyLCD_SetCursor(ux, uy + j);
        MyLCD_WriteIndex(0x0022);
        for (uint16_t i = 0u; i < w; i++)
        {
            MyLCD_WriteData(color);
        }
    }
#endif
}

void MyLCD_draw_sprite(int32_t x, int32_t y, uint16_t w, uint16_t h,
                       const uint16_t *buffer, uint16_t stride)
{
    assert(buffer != NULL && w > 0u && h > 0u);
    assert(x >= 0 && y >= 0 && (uint32_t)x + w <= MYLCD_SCREEN_WIDTH && (uint32_t)y + h <= MYLCD_SCREEN_HEIGHT);

    uint16_t ux = (uint16_t)x;
    uint16_t uy = (uint16_t)y;
    uint32_t ustride = (uint32_t)stride;

#ifndef SIMULATOR
    /* Hardware window + burst (SIMULATOR non emula la finestra GRAM). */
    MyLCD_SetWindow(ux, uy, ux + w - 1u, uy + h - 1u);
    MyLCD_SetCursor(ux, uy);
    MyLCD_WriteIndex(0x0022);

    for (uint16_t row = 0u; row < h; row++)
    {
        const uint16_t *row_ptr = &buffer[row * ustride];
        for (uint16_t col = 0u; col < w; col++)
        {
            MyLCD_WriteData(row_ptr[col]);
        }
    }

    if (!(ux == 0u && uy == 0u && w == MYLCD_SCREEN_WIDTH && h == MYLCD_SCREEN_HEIGHT))
    {
        MyLCD_SetWindow(0u, 0u, MYLCD_SCREEN_WIDTH - 1u, MYLCD_SCREEN_HEIGHT - 1u);
    }
#else
    for (uint16_t row = 0u; row < h; row++)
    {
        const uint16_t *row_ptr = &buffer[row * ustride];
        MyLCD_SetCursor(ux, uy + row);
        MyLCD_WriteIndex(0x0022);
        for (uint16_t col = 0u; col < w; col++)
        {
            MyLCD_WriteData(row_ptr[col]);
        }
    }
#endif
}

void MyLCD_draw_sprite_keyed(int32_t x, int32_t y, uint16_t w, uint16_t h,
                             const uint16_t *buffer, uint16_t stride, uint16_t key_color)
{
    assert(buffer != NULL && w > 0u && h > 0u);
    assert(x >= 0 && y >= 0 && (uint32_t)x + w <= MYLCD_SCREEN_WIDTH && (uint32_t)y + h <= MYLCD_SCREEN_HEIGHT);

    uint16_t ux = (uint16_t)x;
    uint16_t uy = (uint16_t)y;
    uint32_t ustride = (uint32_t)stride;

    for (uint16_t row = 0u; row < h; row++)
    {
        const uint16_t *row_ptr = &buffer[(uint32_t)row * ustride];
        uint16_t col = 0u;

        while (col < w)
        {
            while (col < w && row_ptr[col] == key_color)
            {
                col++;
            }
            if (col >= w)
            {
                break;
            }

            uint16_t run_start = col;
            while (col < w && row_ptr[col] != key_color)
            {
                col++;
            }
            uint16_t run_len = (uint16_t)(col - run_start);

            MyLCD_SetCursor((uint16_t)(ux + run_start), (uint16_t)(uy + row));
            MyLCD_WriteIndex(0x0022);
            for (uint16_t i = 0u; i < run_len; i++)
            {
                MyLCD_WriteData(row_ptr[run_start + i]);
            }
        }
    }
}

/*********************************************************************************************************
      END FILE
*********************************************************************************************************/
