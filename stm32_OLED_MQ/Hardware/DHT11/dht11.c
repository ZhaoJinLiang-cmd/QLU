#include "dht11.h"
#include "Delay.h"


//开始驱动DHT11
void DHT11_Start(void)	   
{                 
	  DHT11_IO_OUT(); 	//设置端口为输出模式
    DHT11_DA_OUT=0; 	//拉低DA
    Delay_ms(20);    	//拉低至少18ms
    DHT11_DA_OUT=1; 	//DA=1 
	  Delay_us(30);     //主机拉高20~40us
}

//等待DHT11的响应
//返回1:未检测到DHT11的存在
//返回0:存在
u8 DHT11_Check(void) 	   
{   
	u8 retry;
	DHT11_IO_IN();			//设置端口为输入模式
   	for(retry=0;retry<100;retry++)
	{
		if(DHT11_DA_IN==0)
		{
			break;
		}
		else{
		Delay_us(1);
		}
	} 
	
	if(retry>=100)return 1;
	else 	
	{
		for(retry=0;retry<100;retry++)
	{
		if(DHT11_DA_IN)
		{
			break;
		}
		else{
		Delay_us(1);
		}
	}
	}
	if(retry>=100)return 1;	    
	else return 0;
}

//接收DHT11传输的一位数据
//返回值：1/0
u8 DHT11_Read_Bit(void) 			 
{
 	u8 retry;
	
	for(retry=0;retry<100;retry++)
	{
		if(DHT11_DA_IN==0)//等待变为低电平
		{
			break;
		}
		else{
		Delay_us(1);
		}
	}
	retry=0;
	for(retry=0;retry<100;retry++)
	{
		if(DHT11_DA_IN)//等待变为高电平
		{
			break;
		}
		else{
		Delay_us(1);
		}
	}
	Delay_us(40);//等待40us
	if(DHT11_DA_IN)return 1;
	else return 0;		   
}

//接收DHT11传输的一个字节
//返回值：接收的数据
u8 DHT11_Read_Byte(void)    
{        
    u8 i,data=0;
	for (i=0;i<8;i++) 
	{
   		data<<=1; 		//每次左移一位
	    data|=DHT11_Read_Bit();	//将读到的一位数据放到dat中
    }				
	
    return data;
}



//接收DHT11传输的一次数据
//temp:温度
//humi:湿度
//返回值：0为正常读	1为读取失败
u8 DHT11_Read_Data(u8 *temp,u8 *humi)    
{        
 	u8 buf[5];
	u8 i;
	DHT11_Start();
	if(DHT11_Check()==0)
	{
		for(i=0;i<5;i++)//读取40位数据
		{
			buf[i]=DHT11_Read_Byte();
		}
		if((buf[0]+buf[1]+buf[2]+buf[3])==buf[4])
		{
			*humi=buf[0];
			*temp=buf[2];
		}
	}else return 1;
	return 0;	    
}


//初始化DHT11的IO口并检测DHT11的存在
//返回1:不存在
//返回0:存在    	 
u8 DHT11_Init(void)
{	 
 	GPIO_InitTypeDef  GPIO_InitStructure;
 	
 	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	 //使能PB端口时钟
	
 	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;				 //PB11端口配置
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; 		 //推挽输出
 	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度为50MHz
 	GPIO_Init(GPIOB, &GPIO_InitStructure);				 //初始化IO口
	
 	GPIO_SetBits(GPIOB,GPIO_Pin_11);						 //PB11 输出高电平
			     

	DHT11_Start();  //复位DHT11
	
	return DHT11_Check();//等待DHT11的回应

} 

