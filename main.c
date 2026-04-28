#define F_CPU 16000000UL
#include <avr/io.h>
#include <stdint.h>

// Constantes
#define BAUD_9600   103
#define ADC_MAX     1023   // resolución de 10 bits

// Prototipos
static void     iniciar_uart(uint16_t ubrr);
static void     uart_enviar_char(char dato);
static char     uart_recibir_char(void);
static void     uart_enviar_cadena(const char *texto);
static void     uart_enviar_numero(uint16_t numero);

static void     iniciar_adc(void);
static uint16_t leer_adc(uint8_t canal);

static void     menu_leer_potenciometro(void);
static void     menu_enviar_ascii(void);

//  MAIN
int main(void)
{
	iniciar_uart(BAUD_9600);
	iniciar_adc();

	for (;;)
	{
		// Mostrar menú
		uart_enviar_cadena("\r\n MENU \r\n");
		uart_enviar_cadena("1. Leer Potenciometro\r\n");
		uart_enviar_cadena("2. Enviar ASCII\r\n");

		// Leer opción y hacer eco
		char opcion = uart_recibir_char();
		uart_enviar_char(opcion);
		uart_enviar_cadena("\r\n");

		// Ejecutar opción seleccionada
		switch (opcion)
		{
			case '1': menu_leer_potenciometro(); break;
			case '2': menu_enviar_ascii();        break;
			default:  uart_enviar_cadena("Opcion no valida.\r\n"); break;
		}
	}
}

// OPCIONES DEL MENÚ
// Opción 1: Lee el canal A0 y envía el valor por UART
static void menu_leer_potenciometro(void)
{
	uart_enviar_cadena("Valor del potenciometro ADC: ");
	uart_enviar_numero(leer_adc(0));
	uart_enviar_cadena("\r\n");
}

// Opción 2: Recibe un carácter y muestra su valor ASCII decimal
static void menu_enviar_ascii(void)
{
	uart_enviar_cadena("Ingrese un caracter: ");
	char caracter = uart_recibir_char();
	uart_enviar_cadena("\r\nCaracter recibido: ");
	uart_enviar_char(caracter);
	uart_enviar_cadena("\r\nValor ASCII decimal: ");
	uart_enviar_numero((uint8_t)caracter);
	uart_enviar_cadena("\r\n");
}

//  UART
// Configura velocidad, habilita RX/TX, formato 8N1
static void iniciar_uart(uint16_t ubrr)
{
	UBRR0H = (uint8_t)(ubrr >> 8);
	UBRR0L = (uint8_t)(ubrr);
	UCSR0B = (1 << RXEN0) | (1 << TXEN0);   // habilitar RX y TX
	UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); // 8 bits, 1 stop, sin paridad
}

// Espera buffer libre y envía un carácter
static void uart_enviar_char(char dato)
{
	while (!(UCSR0A & (1 << UDRE0)));
	UDR0 = dato;
}

// Espera hasta recibir un carácter y lo devuelve
static char uart_recibir_char(void)
{
	while (!(UCSR0A & (1 << RXC0)));
	return UDR0;
}

// Envía una cadena carácter por carácter hasta encontrar '\0'
static void uart_enviar_cadena(const char *texto)
{
	while (*texto)
	uart_enviar_char(*texto++);
}

// Convierte un número entero a texto y lo envía por UART
static void uart_enviar_numero(uint16_t numero)
{
	if (numero == 0)
	{
		uart_enviar_char('0');
		return;
	}

	char buffer[6];   // máximo 5 dígitos para uint16_t + terminador
	uint8_t i = 0;

	while (numero > 0)
	{
		buffer[i++] = (numero % 10) + '0';
		numero /= 10;
	}

	// Enviar dígitos en orden inverso
	while (i > 0)
	uart_enviar_char(buffer[--i]);
}

// ADC
// Configura AVcc como referencia y prescaler /128
static void iniciar_adc(void)
{
	ADMUX  = (1 << REFS0);
	ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

// Selecciona el canal, inicia conversión y devuelve el resultado
static uint16_t leer_adc(uint8_t canal)
{
	ADMUX = (ADMUX & 0xF0) | (canal & 0x07) | (1 << REFS0);
	ADCSRA |= (1 << ADSC);
	while (ADCSRA & (1 << ADSC));
	return ADC;
}