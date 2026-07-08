#ifndef LIBRERIA_H
#define LIBRERIA_H

#include <xc.h>
#include <stdbool.h>
#include <stdio.h>   // Necesaria para usar sprintf
#include <math.h>    // Necesaria para la función logaritmo natural ln -> log()

#define _XTAL_FREQ 8000000UL // Frecuencia de operación (8 MHz)

// =============================================================================
// MODULO 1: SISTEMA BASE & ADC
// =============================================================================
void init_sistema(void);
unsigned int leer_ADC(void);

// =============================================================================
// MODULO 2: SENSOR RESISTIVO NTC 10K (Matemática de Conversión)
// =============================================================================
extern const float BETA;     // Parámetro Beta típico del NTC de 10k
extern const float R0;       // Resistencia del NTC a 25°C (10k ohms)
extern const float T0;       // 25°C expresados en Kelvin (25 + 273.15)
extern const float R_FIJA;   // Resistencia fija de tu divisor (10k ohms)

extern float r_ntc;
extern float v_out;

float calcular_temperatura(unsigned int adc_val);

// =============================================================================
// MODULO 3: PANTALLAS LCD (Control Multidisplay)
// =============================================================================
#define LCD_PORT LATD
#define LCD_TRIS TRISD
#define RS_PIN   LATDbits.LATD5
#define RS_TRIS  TRISDbits.TRISD5
#define RW_PIN   LATDbits.LATD6
#define RW_TRIS  TRISDbits.TRISD6
#define E1_PIN   LATDbits.LATD4 // Habilitador LCD 1 (NTC)
#define E1_TRIS  TRISDbits.TRISD4
#define E2_PIN   LATDbits.LATD7 // Habilitador LCD 2 (DS18B20)
#define E2_TRIS  TRISDbits.TRISD7
#define E3_PIN   LATEbits.LATE0 // Habilitador LCD 3 (Reserva)
#define E3_TRIS  TRISEbits.TRISE0

void LCD_Init(unsigned char lcd);
void LCD_Comando(unsigned char cmd, unsigned char lcd);
void LCD_XY(unsigned char x, unsigned char y, unsigned char lcd);
void LCD_Cadena(const char *cadena, unsigned char lcd);
void LCD_Data(char data, unsigned char lcd);

// =============================================================================
// MODULO 4: SENSOR DIGITAL DS18B20 (Referencia de Laboratorio)
// =============================================================================
#define Resolucion9BITS   0x1F  
#define Resolucion10BITS  0x3F  
#define Resolucion11BITS  0x5F  
#define Resolucion12BITS  0x7F  

// Pines de comunicación One-Wire
#define DQ_LAT   LATBbits.LATB6
#define DQ_PORT  PORTBbits.RB6
#define DQ_TRIS  TRISBbits.TRISB6

// Comandos de la hoja de datos
#define saltarRomDS18B20         0xCC
#define IniciarConversionDS18B20 0x44  
#define LeerMemoriaDS18B20       0xBE  
#define EscribirMemoriaDS18B20   0x4E  

void          DS18B20_Init(void);
void          DS18B20_StartConversion(void);
void          DS18B20_Inicializar_Asincrono(void);
uint8_t       DS18B20_ReadTemperature(void);
unsigned char ds18b20_busy(void);
void          ds18b20_reset(void);
void          ds18b20_write_byte(unsigned char byte);
unsigned char ds18b20_read_byte(void);

// =============================================================================
// MODULO 5: INTERFAZ DE USUARIO (Visualización limpia)
// =============================================================================
void UI_Mostrar_Mensajes_Fijos(void);
void UI_Actualizar_Pantalla_NTC(float temp_ntc);
void UI_Actualizar_Pantalla_DS18B20(void);

extern float ds18b20_temperatura;

#endif