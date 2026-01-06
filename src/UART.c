/***********************************************************************
�ļ����ƣ�LED.C
��    �ܣ�led  IO��ʼ��
��дʱ�䣺2013.4.25
�� д �ˣ�
ע    �⣺
***********************************************************************/
#include "UART.H"

#include "stm32f10x.h"
#include <stm32f10x_usart.h>
#include "stdio.h"
#include "stdint.h"
#include <string.h>

void RS232_Configuration(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
 	USART_InitTypeDef USART_InitStructure; 
	//����ʱ��,
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	//����ʱ��,USART1�ҽ���APB2������
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	//����Ҫ�������ù��ܵ�ʱ��
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);

  /*
  *
	USART1_TX -> PA9 �����������,��Ϊ���ǽ�GIPIOʹ�ö���UART������ʹ��,
	USART1_RX ->	PA10 ��������ģʽ������ʹ������������������
  */				
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;	         
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; 
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
  GPIO_Init(GPIOA, &GPIO_InitStructure);		   

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;	        
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;  
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; //ȥ��Ҳû��ϵ
  GPIO_Init(GPIOA, &GPIO_InitStructure);
	
		//����1��ʼ��
	USART_InitStructure.USART_BaudRate = 9600;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(USART1, &USART_InitStructure);
	//ʹ��USART
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//��Ϊ��֪��ʲôʱ��������Բ����жϵķ�ʽ
	USART_ITConfig(USART1, USART_IT_TC, ENABLE);//�����жϣ����ݷ��͵��������٣����Բ��������ķ�ʽ
	USART_ClearITPendingBit(USART1, USART_IT_TC);//����ж�TCλ
	USART_Cmd(USART1, ENABLE);
	
}

void NVIC_Configuration(void)
{
  NVIC_InitTypeDef   NVIC_InitStructure;

  /* Set the Vector Table base location at 0x08000000 */
  NVIC_SetVectorTable(NVIC_VectTab_FLASH, 0x0);

  /* 2 bit for pre-emption priority, 2 bits for subpriority */
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); 
  
  /* Enable the Ethernet global Interrupt */
  
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;	  
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;	
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	//������������жϣ������������Ƶ����Ӽ���
//	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;	  
//	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;	
//	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
//	NVIC_Init(&NVIC_InitStructure); 
}
/***********************************************************************
�������ƣ�void USART1_IRQHandler(void) 
��    �ܣ����SCI�����ݵĽ��գ�������ʶ
���������
���������
��дʱ�䣺2012.11.22
�� д �ˣ�
ע    ��  RS485�õ���USART3.
***********************************************************************/


u8 RS232InData;
#define USART_BUF_LEN  			200  	//�����������ֽ��� 200
u8 USART_Rxbuf[USART_BUF_LEN];     //���ջ���,���USART_BUF_LEN���ֽ�.
u8 USART_Txbuf[USART_BUF_LEN];     //���ͻ���,���USART_BUF_LEN���ֽ�.
volatile u16 RXPos=0;
volatile uint8_t FrameFlag = 0;
volatile u16 RecvTimeOver=0;  // 超时计数器，10ms为单位
volatile u16 TimeoutFlag = 0; // 超时标志
u16 SendPos,SendBufLen;
uint16_t TxPos = 0;
uint16_t TxLen = 0;
uint8_t tx_reply[4]={0};
volatile uint8_t *TxBuf;   // 指向待发送数据

typedef enum
{
    UART_WAIT_HEAD1,
    UART_WAIT_HEAD2,
    UART_WAIT_LEN,
    UART_WAIT_DATA,
    UART_WAIT_CRC
} UART_State_t;

volatile UART_State_t uart_state = UART_WAIT_HEAD1;
volatile uint8_t data_len = 0;
volatile uint8_t data_cnt = 0;
volatile uint8_t crc_calc = 0;
volatile uint8_t rx_crc = 0;
volatile uint8_t frame_ok = 0;
void USART1_SendFrame(uint8_t *buf, uint16_t len)
{
    TxBuf = buf;      // 保存指针
    TxLen = len;
    TxPos = 0;
    USART_ITConfig(USART1, USART_IT_TXE, ENABLE);
}

void USART1_SendByte(uint8_t data)
{
    USART_SendData(USART1, data);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
}


uint8_t CRC8_Calc(uint8_t *buf, uint8_t len)
{
    uint8_t crc = 0x00;
    for (uint8_t i = 0; i < len; i++)
    {
        crc ^= buf[i];
        for (uint8_t j = 0; j < 8; j++)
        {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x07;
            else
                crc <<= 1;
        }
    }
		USART1_SendByte('B');
    return crc;
}

void USART1_IRQHandler(void)  
{
		//if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)  //�����ж�
		//{
		//	if(RXPos<=USART_BUF_LEN)//������δ��
		///	{
				//USART_Rxbuf[RXPos]=USART_ReceiveData(USART1);//(USART1->DR);	//��ȡ���յ������� ;
				//RXPos++;
			//}
			//RecvTimeOver = 10 ;  //ÿ�ν��յ����ݣ���ʱ���ʱ��10ms
    //} 	
		
	//	if (USART_GetITStatus(USART1, USART_IT_TC) != RESET) 
	//	{
		//		USART_ClearITPendingBit(USART1, USART_IT_TC);           /* Clear the USART transmit interrupt       */
			//  if ( SendPos < SendBufLen )
			//	{
			//		USART_SendData(USART1,USART_Txbuf[SendPos]);
			//		SendPos ++ ;
				//}
					//��������
			//	UART1->DR = data ;
		//}
			    /* ????:TXE(?????) */
    if (USART_GetITStatus(USART1, USART_IT_TXE) != RESET)
    {USART_ClearITPendingBit(USART1, USART_IT_TC);  
        if (TxPos < TxLen)
        {USART1_SendByte('C');
            //USART_SendData(USART1, USART_Txbuf[TxPos++]);
					USART_SendData(USART1, TxBuf[TxPos++]);

        }
        else
        {
            USART_ITConfig(USART1, USART_IT_TXE, DISABLE); // ? ??????
        }
    }
		    // ??
		 if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
		  {
		      uint8_t ch = USART_ReceiveData(USART1);
		 	
		      // 每次收到数据都重置超时计数器
		      RecvTimeOver = 10;
		      
		      switch (uart_state)
		      {
		      case UART_WAIT_HEAD1:
		          if (ch == 0xAA)
		          {
		              RXPos = 0;
		              USART_Rxbuf[RXPos++] = ch;
		              uart_state = UART_WAIT_HEAD2;
		          }
		          break;

		      case UART_WAIT_HEAD2:
		          if (ch == 0x55)
		          {
		              USART_Rxbuf[RXPos++] = ch;
		              uart_state = UART_WAIT_LEN;
		          }
		          else
		          {
		              uart_state = UART_WAIT_HEAD1;
		          }
		          break;

		      case UART_WAIT_LEN:
		          if (ch >= 1 && ch <= 4)
		          {
		              data_len = ch;
		              data_cnt = 0;
		              USART_Rxbuf[RXPos++] = ch;
		              uart_state = UART_WAIT_DATA;
		          }
		          else
		          {
		              uart_state = UART_WAIT_HEAD1;
		          }
		          break;

		      case UART_WAIT_DATA:
		          if (RXPos < USART_BUF_LEN)
		              USART_Rxbuf[RXPos++] = ch;
		          data_cnt++;
		          if (data_cnt >= data_len)
		              uart_state = UART_WAIT_CRC;
		          break;

		      case UART_WAIT_CRC:
		          rx_crc = ch;
		          if (CRC8_Calc(USART_Rxbuf, RXPos) == rx_crc)
		              FrameFlag = 1; // 帧接收完成
		          uart_state = UART_WAIT_HEAD1;
		          break;
		      }
			 
		 	USART_ClearITPendingBit(USART1, USART_IT_RXNE);
		  }

   

}


//void USART1_SendFrame(uint8_t *buf, uint16_t len)
//{
  //  memcpy(USART_Txbuf, buf, len);
   // TxLen = len;
    //TxPos = 0;
    //USART_ITConfig(USART1, USART_IT_TXE, ENABLE); // ????
//}



void RS232_test(void)
{
		// 处理超时标志
		if (TimeoutFlag != 0)
		{
			TimeoutFlag = 0;
			// 可以在这里添加超时处理逻辑，如发送错误响应等
		}
		
		if ( FrameFlag != 0 )
		{USART1_SendByte( 'A');
					
            // 计算数据部分的和
            uint8_t sum = 0;
            for (uint8_t i = 0; i < data_len; i++)
                sum += USART_Rxbuf[3 + i]; // 数据部分从第4个字节开始

            // 构造回复帧
            tx_reply[0] = 0xAA;
            tx_reply[1] = 0x40;
            tx_reply[2] = sum;
            tx_reply[3] = CRC8_Calc(tx_reply, 3);
						
            // 发送回复帧
            USART1_SendFrame(tx_reply, 4);

            // 显示数据到数码管
  //          if (data_len == 1)
    //        {
       //         // 单字节显示
              //  DisplaySingleDigit(USART_Rxbuf[3]);
        //    }
         //   else if (data_len == 2)
          //  {
                // 双字节显示
            //    DisplayTwoDigits(USART_Rxbuf[3], USART_Rxbuf[4]);
           // }
				FrameFlag = 0;
            RXPos = 0; // 重置接收位置
	//	}
	}
}
void uart1_init(void)	
{
		RS232_Configuration();		
	NVIC_Configuration();

}