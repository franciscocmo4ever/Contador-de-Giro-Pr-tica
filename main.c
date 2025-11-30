/*
 * 11_Contador_de_Giro_Pratica.c
 *
 * Created: 16/02/2025 15:19:32
 * Author : franc
 */ 

/*================================================================================================
		Projeto: 11-Contador de Giro (Prática)
		Propósito: Medir RPM de um motor real.
		Processador: ATmega328P (Arduino Pro Mini)
		Frequência do Sistema: 16MHz/1
		Configuração Fusíveis: L=0xFF;H=0xDF;E=0xFF
		Data: Setembro/2020
		Autor: José Carlos

		Revisão: Inicial
=================================================================================================*/

#define CPU_16000000UL 

#include <avr/io.h>
#include <avr/portpins.h>
#include <avr/interrupt.h>
#include <stdint.h>
//====================================================
//Constantes Numéricas
#define Cte_Delay	928
#define Data_Dsp 	0
#define Cmd_Dsp		1
//===================================================
//Macros
#define GERA_ENABLE_DSP				\
PORTB |= (1 << E_Display);			/*Gerando sinal de Enable no display*/	\
asm("nop");\
asm("nop");\
asm("nop");\
asm("nop");\
asm("nop");\
asm("nop");\
asm("nop");\
PORTB &= ~(1 << E_Display)
//--------------------------------------------------------------
//definições dos pórticos
#define Rs_Display	PB4
#define E_Display	PB5
//--------------------------------------------------------------
//Variável para uso bit a bit
unsigned char Ram_Bit;
#define 	bAtlRot		0
#define 	Bit_1		1
#define 	Bit_2		2
#define 	Bit_3		3
#define 	Bit_4		4
#define 	Bit_5		5
#define 	Bit_6		6
#define 	Bit_7		7
//-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-
void Wait (unsigned int delay);
/*---------------------------------------------
				Timer
-----------------------------------------------*/
#define T_Timer1_OVF 0xB1E0		 		 //Equivale a 10ms para Fsystem=16MHZ/1, Prescaler=8
//-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-
void Config_Timer1_OVF();
unsigned char Timer_Mens;
/*---------------------------------------------
				Display LCD
-----------------------------------------------*/
//Constantes do controle do display Display_LCD
#define		CLR_DLY 	0x01	//Comando para limpar display
#define		CSR_HOME   	0x80	//Comando para posicionar cursor no inicio
#define		MODO_DCB   	0x0F    //Display no modo: display on, cursor ;on e "blink" on (pisc.)
#define		MODO_DC    	0x0E    // Display on, cursor on, blink off
#define		MODO_CB    	0x0B    //Display off, cursor on, blink on
#define		MODO_C     	0x0A    // Display off, cursor on, blink off
#define		MODO_D     	0x0C    //Display on, cursor off, blink off
#define		INC_CSR    	0x06    //Incrementa posicao do cursor (dir.)
#define		DEC_CSR    	0x04    //Decrementa posicao do cursor (esq.)
#define		WRD_WR     	0x05    //Desloca palavra para direita mantem posicao do cursor
#define		WRD_LF     	0x07    //Desloca palavra para esquerda; mantem posicao do cursor
#define		CSR_WR     	0x14    //Desloca cursor para direita
#define		CSR_LF     	0x10    //Desloca cursor para esquerda
#define		WR_WR      	0x18    //Desloca display interiro p/ direita
#define		WR_LF      	0x1C    // Desloca display interiro p/ esquerda
#define		M8B5X1     	0x34    //Dados de 8 bits; fonte em 5x10 pts(para displays de 2 linhas)
#define		M8B5X7     	0x38    //Dados de 8 bits; fonte em 5x7 pts (para displays de 2 linhas)
#define		M4B5X7     	0x28    //Dados de 4 bits; fonte em 5x7 pts (para displays de 2 linha)
#define 	Linha1		0x80	//Endereco da linha 1, coluna -1
#define		Linha2      0xC0    //Endereco da linha 2, coluna -1
//-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-
void Inicilaiza_LCD ();
void Move_Cursor (unsigned char Pos_Cursor);
void Mens_LCD (uint8_t Pos_Cursor, __flash const uint8_t *pont_mens);
void EnvDataLCD (unsigned char data_display,unsigned char cmd_data);
void Escreve_Num_LCD(uint8_t Pos_Cursor,uint8_t Qtde_Algarismos, uint32_t Num_LCD);
void Escreve_String_LCD (unsigned char Pos_LCD, char *Strg_LCD);
//===========================================================
//			Declarações do programador
//===========================================================
#define Tempo_1Seg 1000/10
#define Qtde_Pulsos	1			//NÚMERO DE PULSOS PARA 1 VOLTA

unsigned char Timer_1s;
unsigned int Cont_Giros;
unsigned int RPS;			//Rotação por segundo
unsigned int RPM;			//Rotação por minuto

void Config_Timer0_Ext_Clk();

//-----------------------------------------------------------
int main(void)
{
	//======================================================
	//				Inicializando o sistema
	//------------------------------------------------------
						// PB7	PB6	PB5	PB4	PB3	PB2	PB1	PB0
	DDRB = 0xFF;		//  W	 W	 W	 W	 W	 W	 W	 W

						// PD7	PD6	PD5	PD4	PD3	PD2	PD1	PD0
	DDRD = 0b00001111;	//  R	 R	 R	 R	 W	 W	 W	 W

	DDRC |= (1 << PC0);		//PC0 escrita
	DDRC |= (1 << PC1);		//PC1 escrita
	DDRC |= (1 << PC2);		//PC2 escrita
	
	Ram_Bit = 0x00;
	
	Wait(100);						//Um bom tempo para o LCD acordar
	Inicilaiza_LCD();
	Config_Timer1_OVF();			//Configurando o Timer 1
	
	Config_Timer0_Ext_Clk();		//Configura Timer 0 para ser "clockado" externamente

	SREG |= (1 << 7);				//Habilita Global interrupção
	
	Escreve_String_LCD(1,"Contador de Giro");
	//Escreve_String_LCD(17,"Querer Aprender");
//----------------------------------------------------------------------------
	Timer_1s = Tempo_1Seg;
	Escreve_String_LCD(17,"RPS:    RPM:");
	while(1)
	{	
		if((Ram_Bit & (1 << bAtlRot)) != 0)			//Saiu pelo tempo 1 segundo
		{
			Escreve_Num_LCD(21,3,RPS);		//Mostra as rotações por segundo
			Escreve_Num_LCD(29,4,RPM);		//Mostra as rotações por Minuto
			Ram_Bit &= ~(1 << bAtlRot);		//Limpa o flag de atualização do display
		}	
	}//Fim while (1)

}//Fim main
/*=============================================================================
							Tratamento das Interrupções
===============================================================================*/
//								TIMER 1
//------------------------------------------------------------------------------
ISR(TIMER1_OVF_vect)          // interrupção por Overflow no TIMER1
{
	TCNT1 = T_Timer1_OVF;	//Recarrega o Timer 1
	
	//----------------------------------------
	//     Temporizador de 1 segundo
	//---------------------------------------
	
	if(Timer_1s > 0)
	Timer_1s--;
}
//===============================================================================
//								TIMER 0
//-------------------------------------------------------------------------------

ISR(TIMER0_OVF_vect)
{
	
	TCNT0 = 256-Qtde_Pulsos;
	
	Cont_Giros++;			//Conta um giro
		
	if(Timer_1s == 0)
	{
		RPS = Cont_Giros;
		RPM = RPS*60;
		Ram_Bit |= (1 << bAtlRot);		//Habilita atualizar o display
		Timer_1s = Tempo_1Seg;
		Cont_Giros = 0;
	}
}	
/*===============================================================
Rotina: Config_Timer1_OVF
Função: Configura o Timer 1 para Overflow
Chamada: Config_Timer1_OVF
Comentário: Prescaler = 8; Tempo de Interrupção = T_Timer1_OVF
Exemplo: N/A
-----------------------------------------------------------------*/
void Config_Timer1_OVF()
 {
	TCCR1A = 0;                     //Configura timer para operação normal
	TCCR1B = 0x00;                  //Limpa registrador
	TCCR1B |= (1<< CS11);   		//Configura prescaler para 8: CS11 = 1

	TCNT1 = T_Timer1_OVF;			//Configura registro do tempo de interrupção

	TIMSK1 |= (1 << TOIE1);         // Habilita a interrupção do TIMER1

	//SREG |= (1 << 7);				/Habilita Global interrupção
 }
 /*===============================================================
Rotina: Config_Timer0_Ext_Clk
Função: Configura o Timer 0 para rodar com clock externo
Chamada: Config_Timer0_Ext_Clk
Comentário:
Exemplo: N/A
-----------------------------------------------------------------*/
void Config_Timer0_Ext_Clk()
 {
	TCCR0A = 0x00;                  //Configura timer para operação normal
	TCCR0B = 0x00;                  //Limpa registrador
	
	//Modo normal overflow = 0xFF
	TCCR0A &= ~(1 << WGM00);
	TCCR0A &= ~(1 << WGM01);
	TCCR0B &= ~(1 << WGM02);

	//Conta tempo pelo T0 (Pino PD4)
	TCCR0B |= (1<< CS02);   		
	TCCR0B |= (1<< CS01);
	TCCR0B |= (1<< CS00);

	TCNT0 = 256-Qtde_Pulsos;

	TIMSK0 |= (1 << TOIE0);         // Habilita a interrupção do TIMER0

	//SREG |= (1 << 7);				/Habilita Global interrupção
 }
/*====================================================
		ROTINAS DE CONTROLE DO LCD 16x2
====================================================
Rotina: Inicializa LCD
Função:	Gera comandos para inicializar o LCD
Chamada: Inicializa_LCD ()
Comentário: ---
Exemplo: ---
-----------------------------------------------------------------*/
void Inicilaiza_LCD ()
{
//---------------------------
//			Fase 1
//---------------------------
								//	DB7	DB6	DB5	DB4	DB3	DB2	DB1 DB0
	PORTB = (0x03);				//	0	0	1	1	0	0	0	0
	GERA_ENABLE_DSP;
	Wait(10);
	PORTB = (0x03);				//	0	0	1	1	0	0	0	0
	GERA_ENABLE_DSP;
	Wait(10);
	PORTB = (0x03);				//	0	0	1	1	0	0	0	0
	GERA_ENABLE_DSP;
	Wait(10);
//--------------------------
//			Fase 2
//--------------------------	//	DB7	DB6	DB5	DB4	DB3	DB2	DB1 DB0
	PORTB = (0x02);				//	0	0	1	0	0	0	0	0
	GERA_ENABLE_DSP;
	PORTB = (0x02); 			//	0	0	1	0	0	0	0	0
	GERA_ENABLE_DSP;
	PORTB = (0x08);				//	1	0	0	0	0	0	0	0  - 2 linhas Matriz 5x8
	GERA_ENABLE_DSP;
	Wait(10);

//-----------------------------
//			Fase 3
//-----------------------------	//	DB7	DB6	DB5	DB4	DB3	DB2	DB1 DB0
	PORTB = (0x00);				//	0	0	0	0	0	0	0	0
	GERA_ENABLE_DSP;
	PORTB = (0x0C);				//	1	1	0	0	0	0	0	0 - Display On, Cursor Off, Blink Off
	GERA_ENABLE_DSP;
	Wait(10);
//--------------------------------
//			Fase 4
//-----------------------------	//	DB7	DB6	DB5	DB4	DB3	DB2	DB1 DB0
	PORTB = (0x00);				//	0	0	0	0	0	0	0	0
	GERA_ENABLE_DSP;
	PORTB = (0x01);				//	0	0	0	1	0	0	0	0
	GERA_ENABLE_DSP;
	Wait(10);

//---------------------------
//			Fase 5
//---------------------------	//	DB7	DB6	DB5	DB4	DB3	DB2	DB1 DB0
	PORTB = (0x00);				//	0	0	0	0	x	x	x	x
	GERA_ENABLE_DSP;
	PORTB = (0x03);				//	0	0	1	1	x	x	x	x
	GERA_ENABLE_DSP;
	Wait(10);
}
/*====================================================
Rotina: Move_Cursor
Função:	Coloca o cursor na posição desejada
Chamada: Move_Cursor(<posição desejada>)
Comentário: Em um LCD 16x2, a 1a linha começa com 1 e termina com 16
			e a segunda linha começa com 17 e termina com 32
Exemplo: Move_Cursor(10) coloca o cursor na 10a coluna da 1a linha
		 Move_Cursor(20) coloca o cursor na 4a coluna da 2a linha
------------------------------------------------------*/
void Move_Cursor (unsigned char Pos_Cursor)
{

 if (Pos_Cursor <= 16)
    {
		Pos_Cursor--;   		                //Corrige. A 1a posição é zero
		EnvDataLCD (Pos_Cursor + Linha1,Cmd_Dsp);	   //0x80 é o endereço da 1ª posição, 1ª linha
		Wait (2);
	}
	else
	{
		EnvDataLCD (Pos_Cursor - 17 + Linha2,Cmd_Dsp);
		Wait (2);
	}

}
//==============================================================================================
/* Rotina: Escreve_String_LCD
 * Função: Coloca no display a string da chamada da rotina.
 * A rotina foi feita originalmente para displays com 16 colunas então, o número máximo de caracteres
 * em cada linha deve ser de 16.
 * A primeira coluna da Linha 1 é Posição 1
 * Na chama da rotina, quando a quantidade de caracteres for menor que 16, não é preciso completar com
 * espaços para preencher a linha. A rotina ao identificar o \0 que é colocado automaticamente pelo
 * compilador depois da última aspas dupla completa com espaços o restante da linha. *
 * Quando a quantidade de caracteres for menor que 16 e se desejar preservar o restante do conteúdo da
 * linha, coloque um \03 (ETX) depois do último caracter.
 * Exemplos:
 * 1 - Suponha que no final da linha 1 do diplay tenha uma string  [          Valor =   ] e que se queira
 * escrever "Compare" preservando o final da linha. Nesse caso a chamada será:
 * Escreve_String_Display (01,"Compare\03"). No display irá aparecer [Compare Valor =   ]
 *
 * 2 - Suponha na mesma situação que se deseja escrever na linha 1 "Compare" e apagar o restante
 * da linha. A chamada será Escreve_String_Display (01,"Compare")
 * No display irá aparecer [Compare       ]
 *
 * 3 -  Pode haver casos que queira iniciar depois da posição 1 da coluna. Nesse caso, as regras
 * acima são as mesmas. Caso se extrapole o limite de colunas, a rotina irá truncar a string.
 -------------------------------------------------------------------------------------------------*/
void Escreve_String_LCD (unsigned char Pos_LCD, char *Strg_LCD)
{
	unsigned char x,y;

	Move_Cursor (Pos_LCD);
	if (Pos_LCD > 16)
	y = 33-Pos_LCD;
	else
	y = 17-Pos_LCD;

	for (x = 0; x < y; x++)
	{
		if(*Strg_LCD == 0 || *Strg_LCD == 03 ) break;

		else
		{
			EnvDataLCD(*Strg_LCD,Data_Dsp);
			Strg_LCD++;
		}

	}
	if(*Strg_LCD == 0 && x < y)	//Completa com espaços o restante da linha...
							//...se NÃO encontrou caracter finalizador ETX (03)
	{
		for(x = x; x < y; x++)
		EnvDataLCD (' ',Data_Dsp);
	}
}
/*====================================================
Rotina: void Mens_LCD (unsigned char Pos_Cursor, unsigned char *pont_mens)
Função: Escreve uma mensagem no LCD de até 16 caracteres a partir
		da posição do cursor informada na chamada da rotina
Chamada: Mens_LCD (<posição do cursor>,<ponteiro da mesagem>)
Comentário: A rotina não verifica se haverá estouro do espaço reservado
			para a mensagem. A mensagem deve estar previamente declarada
Exemplo: Supondo uma mensagem assim declarada previamente:
		_flash const uint8_t Mens_01[]="Querer Aprender;

		Mens_LCD (1,Mens_01) irá escrever Querer Aprender
		na 1a linha do LCD iniciando da posição 1.
-----------------------------------------------------*/
void Mens_LCD (uint8_t Pos_Cursor, __flash const uint8_t *pont_mens)
{
	unsigned char i;

	Move_Cursor(Pos_Cursor);

	while ((i = *pont_mens)!= 0)
	{
		EnvDataLCD (i,Data_Dsp);
		pont_mens++;
		Wait (2);
	}

}
/*===============================================================================================
Rotina: EnvDataLCD
Função: Escreve um caracter no display. O caracter deve vir no valor correspondente ascii
-------------------------------------------------------------------------------------------- */
unsigned char PortB_Img;

void EnvDataLCD (unsigned char data_display,unsigned char cmd_data)
{

	PortB_Img = (data_display & 0xF0) >> 4;	//Separa o nible superior do dado

	if(cmd_data == Cmd_Dsp)				//É comando?
	PortB_Img &= ~(1 << Rs_Display);	//Coloca 0 em RS
	else
	PortB_Img |= (1 << Rs_Display);		//Configura para escrever dados no LCD

	PORTB = PortB_Img;					//Coloca os dados na saída

	GERA_ENABLE_DSP;					//Gerando sinal de Enable no display

	//Montando o nibble inferior no PortB_Img
	PortB_Img = data_display & 0x0F;	//Separa o nible inferior do dado

	if(cmd_data == Cmd_Dsp)			//É comando?
	PortB_Img &= ~(1 << Rs_Display);	//Coloca 0 em RS
	else
	PortB_Img |= (1 << Rs_Display);		//Configura para escrever dados no LCD

	PORTB = PortB_Img;					//Coloca os dados na saída

	GERA_ENABLE_DSP;					//Gerando sinal de Enable no display

	Wait (2);
}
/*=======================================================================
Rotina: Escreve_Num_LCD
Função: Escreve um número decimal até 65535 no LCD na posição desejada
Chamada:Escreve_Num_LCD(<Posição do Cursor>,<Quantidade de algarismos>,<Número a ser escrito>
Comentário: A rotina previne-se se a quantidade de algarismos for maior que 5
			colocando a string '?????'.
Exemplo:	Para escrever o número 2754 com 5 algarismos a partir da posição 8 faça:
			Escreve_Num_LCD(8,5,2754). No display irá aparecer,02754

			O mesmo número com 4 algarismos será mostrado 2754.

			Com 3 algarismos: 754
-----------------------------------------------------*/
void Escreve_Num_LCD(uint8_t Pos_Cursor,uint8_t Qtde_Algarismos, uint32_t Num_LCD)
{
	uint8_t Dez_Milhar;
	uint8_t Unid_Milhar;
	uint8_t Centena;
	uint8_t Dezena;
	uint8_t Unidade;


    Dez_Milhar = Num_LCD/10000;			//26781/10000=2 => Peguei a dezena da milhar
    Unid_Milhar = (Num_LCD/1000)%10;	//26781/1000=26 => 26/10=2 => Resto = 6 => Peguei a unidade de milhar
    Centena = (Num_LCD/100)%10;			//26781/100=267 => 267/10=26 => Resto = 7 => Peguei a centena
    Dezena = (Num_LCD/10)%10;			//26781/10=2678 => 2678/10=267 => Resto = 8 => Peguei a dezena
	Unidade = Num_LCD%10;				//26781/10=2678 => Resto=1 => Peguei a unidade

	Move_Cursor(Pos_Cursor);

	switch (Qtde_Algarismos)
	{
		case	5:
		EnvDataLCD(Dez_Milhar + '0',Data_Dsp);

		case	4:
		EnvDataLCD(Unid_Milhar + '0',Data_Dsp);

		case	3:
		EnvDataLCD(Centena + '0',Data_Dsp);

		case	2:
		EnvDataLCD(Dezena + '0',Data_Dsp);

		case	1:
		EnvDataLCD(Unidade + '0',Data_Dsp);
		break;
	}

}
/*-----------------------------------------------------------------
Rotina:	Wait
Função: Gera um delay em milessegundos
Devolve: Nada
Chamada: Wait (<tempo em milessegundos>)
Comentário: A rotina pode gerar tempos de 1 a 65535 milessegundos
Exemplo: Wait(100), gera um delay de 100ms.
-----------------------------------------------------------------*/
void Wait (unsigned int delay)
{
	unsigned int constante_1ms = Cte_Delay;		//Esse valor é o responsável pelo tempo de 1ms

	while(delay > 0)
	{
		//--------//Gerando 1ms--------
		while(constante_1ms > 0)
		{
			constante_1ms--;		//Decrementa o registro de 1ms
		}
		delay--;

		constante_1ms = Cte_Delay;
	}
}
/*====================================================
Rotina:
Função:
Chamada:
Comentário:
Exemplo:
-----------------------------------------------------*/
/*====================================================
Rotina:
Função:
Chamada:
Comentário:
Exemplo:
-----------------------------------------------------*/
/*====================================================
Rotina:
Função:
Chamada:
Comentário:
Exemplo:
-----------------------------------------------------*/
/*====================================================
* Rotina:
* Função:
* Chamada:
* Comentário:
* Exemplo:
*
*
* -----------------------------------------------------*/
