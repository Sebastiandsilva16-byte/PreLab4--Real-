/*
 * PreLab4
 *
 * Author: Sebastian Da Silva 
 */
// ====================================================================
// Libraries
#define F_CPU 16000000UL
#define __AVR_ATmega328P__
#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>
// ====================================================================
// Variables
// Variable global para el contador (0-255)
	volatile uint8_t contador = 0;
// Variables para anti-rebote
	volatile uint8_t flag_suma = 0;
	volatile uint8_t flag_resta = 0;
	volatile uint8_t temporizador = 0;

// ====================================================================
// Function prototypes
void setup_pins(void);
void actualizar_leds(void);
void setup_interrupciones(void);
void setup_timer(void);

// ====================================================================
// Main Function
int main(void)
{
	setup_pins();
	setup_timer();           
	setup_interrupciones();
	actualizar_leds();
	
	while(1)
	{
		// Bucle principal vacío
	}
}
// ====================================================================
// NON-Interrupt subroutines
	void setup_pins(void) {
		// D2 y D3 como entrada con pull-up
		// D2 = PD2, D3 = PD3 (están en PORTD)
		PORTD |= (1 << PD2) | (1 << PD3);   // Activa pull-ups
		DDRD &= ~((1 << PD2) | (1 << PD3)); // Entrada
	
		// PORTB bits 0-5 como salida
		DDRB |= (1 << PB0) | (1 << PB1) | (1 << PB2) | (1 << PB3) | (1 << PB4) | (1 << PB5);
	
		// PORTD bits 4-7 como salida
		DDRD |= (1 << PD4) | (1 << PD5) | (1 << PD6) | (1 << PD7);
		
		// PC0 a PC5 como salida (PORTC bits 0-5)
		DDRC |= (1 << PC0) | (1 << PC1) | (1 << PC2) | (1 << PC3) | (1 << PC4) | (1 << PC5);
	}
// Función para actualizar los 8 LEDs
// PB0  - PB5, PD4, PD5 
	
void actualizar_leds(void)
{
	// PORTB bits 0-5 (6 LEDs )
	PORTB = contador & 0x3F;  // Máscara 0x3F = 00111111 (bits 0-5)
	
	// PORTD bits 4-5 (2 LEDs )
	if(contador & (1 << 6)) {   // Bit 6
		PORTD |= (1 << PD4);
		} else {
		PORTD &= ~(1 << PD4);
	}
	
	if(contador & (1 << 7)) {   // Bit 7 (MSB)
		PORTD |= (1 << PD5);
		} else {
		PORTD &= ~(1 << PD5);
	}
}

void setup_interrupciones(void)
{
	// Configurar INT0 (PD2) para flanco de bajada
	EICRA |= (1 << ISC01);     // Flanco de bajada
	EICRA &= ~(1 << ISC00);
	
	// Configurar INT1 (PD3) para flanco de bajada
	EICRA |= (1 << ISC11);     // Flanco de bajada
	EICRA &= ~(1 << ISC10);
	
	// Habilitar INT0 e INT1
	EIMSK |= (1 << INT0) | (1 << INT1);
	
	// Habilitar interrupciones globales
	sei();
}
// Configurar Timer0 para interrupción cada 10ms
void setup_timer(void)
{
	// Timer0 en modo CTC
	TCCR0A |= (1 << WGM01);
	// Prescaler 64 -> 16MHz/64 = 250kHz
	TCCR0B |= (1 << CS01) | (1 << CS00);
	// OCR0A = 249 -> 250000/2500 = 100Hz (10ms)
	OCR0A = 249;
	// Habilitar interrupción por comparación
	TIMSK0 |= (1 << OCIE0A);
}
	
	
// ====================================================================
// Interrupt routines
// Interrupción para PD2 (suma)
ISR(INT0_vect)
{
	_delay_ms(50);  // Delay al inicio, no al final
	if(!(PIND & (1 << PD2))) {  // Verificar que sigue presionado
		contador++;
		if(contador > 255) contador = 0;
		actualizar_leds();
	}
}
// Interrupción para PD3 (resta)
ISR(INT1_vect)
{
	_delay_ms(50);
	if(!(PIND & (1 << PD3))) {
		if(contador > 0) contador--;
		else contador = 255;
		actualizar_leds();
	}
}
// Timer0 para anti-rebote (cada 10ms)	
	ISR(TIMER0_COMPA_vect)
	{
		temporizador++;
		
		// Procesar suma con anti-rebote
		if(flag_suma && temporizador >= 5) {  // 50ms (5 * 10ms)
			contador++;
			if(contador > 255) contador = 0;
			actualizar_leds();
			flag_suma = 0;
		}
		
		// Procesar resta con anti-rebote
		if(flag_resta && temporizador >= 5) {  // 50ms (5 * 10ms)
			if(contador > 0) {
				contador--;
				} else {
				contador = 255;
			}
			actualizar_leds();
			flag_resta = 0;
		}
	}