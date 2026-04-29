#define F_CPU 16000000UL
#include <avr/io.h>
#include <stdint.h>

// Constantes
#define BAUD_9600       103     // UBRR = (16000000 / (16 × 9600)) - 1
#define ADC_MAX         1023    // resolución de 10 bits

// Mascaras de los LEDs
#define LEDS_PORTB  ((1<<PB5)|(1<<PB4)|(1<<PB3)|(1<<PB2)|(1<<PB1)|(1<<PB0))
#define LEDS_PORTD  ((1<<PD7)|(1<<PD6))

// Prototipos UART
static void     iniciar_uart(uint16_t ubrr);
static void     uart_enviar_char(char dato);
static char     uart_recibir_char(void);
static void     uart_enviar_cadena(const char *texto);
static void     uart_enviar_numero(uint16_t numero);

// Prototipos ADC
static void     iniciar_adc(void);
static uint16_t leer_adc(uint8_t canal);

// Prototipos LEDs
static void     iniciar_leds(void);
static void     mostrar_en_leds(uint8_t dato);

// Prototipos menú
static void     opcion_potenciometro(void);
static void     opcion_ascii(void);

//  MAIN
int main(void)
{
	iniciar_uart(BAUD_9600);
	iniciar_adc();
	iniciar_leds();

	for (;;)
	{
		uart_enviar_cadena("\r\n MENU \r\n");
		uart_enviar_cadena("1. Leer Potenciometro\r\n");
		uart_enviar_cadena("2. Enviar ASCII\r\n");
		uart_enviar_cadena("Seleccione una opcion: ");

		char opcion = uart_recibir_char();
		uart_enviar_char(opcion);
		uart_enviar_cadena("\r\n");

		switch (opcion)
		{
			case '1': opcion_potenciometro(); break;
			case '2': opcion_ascii();         break;
			default:  uart_enviar_cadena("Opcion no valida.\r\n"); break;
		}
	}
}

//  OPCIONES DEL MENÚ
// Opción 1: lee A0 y envía el valor por UART
static void opcion_potenciometro(void)
{
	uart_enviar_cadena("Valor ADC: ");
	uart_enviar_numero(leer_adc(0));
	uart_enviar_cadena("\r\n");
}

// Opción 2: recibe un carácter, muestra su valor ASCII y lo refleja en LEDs
static void opcion_ascii(void)
{
	uart_enviar_cadena("Ingrese un caracter: ");

	uint8_t ascii = (uint8_t)uart_recibir_char();

	uart_enviar_cadena("\r\nCaracter recibido: ");
	uart_enviar_char((char)ascii);
	uart_enviar_cadena("\r\nValor ASCII decimal: ");
	uart_enviar_numero(ascii);
	uart_enviar_cadena("\r\n");

	mostrar_en_leds(ascii);
}

// Configura los 8 pines como salidas y los apaga
static void iniciar_leds(void)
{
	DDRB  |=  LEDS_PORTB;  
	DDRD  |=  LEDS_PORTD;
	PORTB &= ~LEDS_PORTB;
	PORTD &= ~LEDS_PORTD;
}

// Muestra los 8 bits del dato en los LEDs correspondientes
static void mostrar_en_leds(uint8_t dato)
{
	// Limpiar LEDs sin tocar otros pines
	PORTB &= ~LEDS_PORTB;
	PORTD &= ~LEDS_PORTD;

	// Bits 7-2  PORTB (PB5-PB0) con un desplazamiento de 2
	// dato >> 2 alinea los bits 7-2 con PB5-PB0
	PORTB |= (dato >> 2) & LEDS_PORTB;

	// Bits 1-0  PORTD (PD7-PD6) con un desplazamiento de 5
	// (dato & 0x03) << 6 alinea los bits 1-0 con PD7-PD6
	PORTD |= (dato & 0x03) << 6;
}

//  UART
// Configura velocidad (UBRR), habilita RX/TX, formato 8N1
static void iniciar_uart(uint