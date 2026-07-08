#include "LIBRERIA.h"

// Definición física de las constantes del NTC
const float BETA = 3950.0;     
const float R0 = 10000.0;      
const float T0 = 298.15;       
const float R_FIJA = 9630.0;  

// Definición física de variables globales
float r_ntc = 0.0;
float v_out = 0.0;
float ds18b20_temperatura = 0.0f;

// =============================================================================
// MODULO 1: CONFIGURACIÓN HARDWARE BASE
// =============================================================================
void init_sistema(void) {
    // Configurar oscilador interno a 8 MHz
    OSCCON = 0b01110010; 
    while(!OSCCONbits.IOFS); // Esperar estabilidad del reloj
    
    // Configurar pines del ADC
    TRISAbits.RA0 = 1;   // Pin RA0 (AN0) como entrada analógica
    ADCON1 = 0x0E;       // AN0 analógico, VREF internas, el resto digitales
    ADCON2 = 0x91;       // Justificación derecha, 4 TAD, FOSC/8
    ADCON0 = 0x01;       // Canal AN0 habilitado y módulo ADC encendido
}

unsigned int leer_ADC(void) {
    ADCON0bits.GO_DONE = 1;     // Iniciar conversión ADC
    while(ADCON0bits.GO_DONE);  // Espera por hardware (Microsegundos)
    return (unsigned int)((ADRESH << 8) + ADRESL);
}

// =============================================================================
// MODULO 2: PROCESAMIENTO MATEMÁTICO DEL SENSOR RESISTIVO (NTC)
// =============================================================================
float calcular_temperatura(unsigned int adc_val) {
    if (adc_val == 0) return -99.9f;
    if (adc_val >= 1023) return 99.9f;
    
    // 1. Despeje matemático del Voltaje capturado por el ADC (10 bits -> 1023)
    v_out = ((float)adc_val * 5.0f) / 1023.0f;
    
    // 2. Cálculo de la Resistencia real del NTC basándose en el divisor de tensión
    r_ntc = R_FIJA * ((5.0f / v_out) - 1.0f);
    
    // 3. Ecuación Simplificada de Steinhart-Hart basada en el parámetro Beta
    float log_r = log(r_ntc / R0); 
    float temp_kelvin = 1.0f / ((1.0f / T0) + (1.0f / BETA) * log_r);
    
    // 4. Conversión final de escala Absoluta (Kelvin) a Celsius
    float temp_celsius = temp_kelvin - 273.15f;
    
    return temp_celsius;
}

// =============================================================================
// MODULO 3: PROTOCOLO BAJO NIVEL PARA PANTALLAS LCD (MULTIDISPLAY)
// =============================================================================
void LCD_Enable(unsigned char lcd) {
    if (lcd == 1) {
        E1_PIN = 1; __delay_us(1); E1_PIN = 0;
    } else if (lcd == 2) {
        E2_PIN = 1; __delay_us(1); E2_PIN = 0;
    } else if (lcd == 3) {
        E3_PIN = 1; __delay_us(1); E3_PIN = 0;
    }
    __delay_us(40); 
}

void LCD_Nibble(unsigned char nibble, unsigned char lcd){
    LCD_PORT &= 0xF0;           
    LCD_PORT |= (nibble & 0x0F);
    LCD_Enable(lcd);
}

void LCD_Comando(unsigned char cmd, unsigned char lcd) {
    RS_PIN = 0;
    RW_PIN = 0;
    LCD_Nibble(cmd >> 4, lcd);
    LCD_Nibble(cmd & 0x0F, lcd);
    __delay_ms(2);
}

void LCD_Data(char data, unsigned char lcd) {
    RS_PIN = 1;
    RW_PIN = 0;
    LCD_Nibble(data >> 4, lcd);
    LCD_Nibble(data & 0x0F, lcd);
    __delay_ms(2);
}

void LCD_Init(unsigned char lcd) {
    LCD_TRIS &= 0xF0; 
    RS_TRIS = 0;
    RW_TRIS = 0;
    E1_TRIS = 0;
    E2_TRIS = 0;
    E3_TRIS = 0;   

    __delay_ms(20);

    RS_PIN = 0;
    RW_PIN = 0;

    LCD_Nibble(0x03, lcd);
    __delay_ms(5);
    LCD_Nibble(0x03, lcd);
    __delay_us(150);
    LCD_Nibble(0x03, lcd);
    LCD_Nibble(0x02, lcd); 

    LCD_Comando(0x28, lcd); 
    LCD_Comando(0x0C, lcd); 
    LCD_Comando(0x06, lcd); 
    LCD_Comando(0x01, lcd); 
    __delay_ms(2);
}

void LCD_XY(unsigned char x, unsigned char y, unsigned char lcd) {
    unsigned char dir;
    switch (y) {
        case 1: dir = 0x80 + (x - 1); break; 
        case 2: dir = 0xC0 + (x - 1); break; 
        case 3: dir = 0x94 + (x - 1); break; // Compatible con 20x4
        case 4: dir = 0xD4 + (x - 1); break; 
        default: dir = 0x80; break;          
    }
    LCD_Comando(dir, lcd);
}

void LCD_Cadena(const char *cadena, unsigned char lcd) {
    while (*cadena) {
        LCD_Data(*cadena++, lcd);
    }
}

// =============================================================================
// MODULO 4: PROTOCOLO ONE-WIRE SENSOR DIGITAL DS18B20
// =============================================================================
void ds18b20_reset(void){
    DQ_TRIS = 0;       
    DQ_LAT = 0;        
    __delay_us(480);   

    DQ_TRIS = 1;       
    __delay_us(70);    

    if (DQ_PORT == 0)
        __delay_us(410); 
    else {
        // Alerta de desconexión / Línea flotante
    }
}

void ds18b20_write_bit(unsigned char bit){
    DQ_TRIS = 0;     
    DQ_LAT = 0;      

    if (bit) {
        __delay_us(6);    
        DQ_TRIS = 1;      
        __delay_us(64);   
    } else {
        __delay_us(60);   
        DQ_TRIS = 1;      
        __delay_us(10);   
    }
}

void ds18b20_write_byte(unsigned char byte){
    for (char i = 0; i < 8; i++) {
        ds18b20_write_bit(byte & 0x01);  
        byte >>= 1;                      
    }
}

unsigned char ds18b20_read_bit(void){
    unsigned char bit;
    DQ_TRIS = 0;
    DQ_LAT = 0;
    __delay_us(2);     
    DQ_TRIS = 1;       
    __delay_us(13);    
    bit = DQ_PORT;     
    __delay_us(45);    
    return bit;
}

unsigned char ds18b20_read_byte(void){
    unsigned char i, byte = 0;
    for (i = 0; i < 8; i++) {
        if (ds18b20_read_bit())
            byte |= (1 << i);  
    }
    return byte;
}

unsigned char ds18b20_busy(void) {
    unsigned char busy;
    DQ_TRIS = 1;       
    __delay_us(2);

    DQ_TRIS = 0;
    DQ_LAT = 0;
    __delay_us(2);
    DQ_TRIS = 1;       
    __delay_us(10);

    busy = !DQ_PORT;  
    __delay_us(55);    
    return busy;
}

void DS18B20_Init(void) {
    ds18b20_reset();
    ds18b20_write_byte(saltarRomDS18B20);          
    ds18b20_write_byte(EscribirMemoriaDS18B20);    

    ds18b20_write_byte(0x00); // TH = 0°C
    ds18b20_write_byte(0x00); // TL = 0°C
    ds18b20_write_byte(Resolucion10BITS); // 10 bits de resolución de muestreo
}

void DS18B20_StartConversion(void){
    ds18b20_reset();
    ds18b20_write_byte(saltarRomDS18B20);
    ds18b20_write_byte(IniciarConversionDS18B20);
}

void DS18B20_Inicializar_Asincrono(void){
    // Inicia hardware básico sin bucles de retardo ciegos para evitar colgar el flujo
    DS18B20_Init();           
    DS18B20_StartConversion(); 
}

uint8_t DS18B20_ReadTemperature(void) {
    unsigned char data[9];
    int16_t temp_raw;

    if (ds18b20_busy()) return 0; // Si sigue convirtiendo, libera el control inmediatamente

    ds18b20_reset();
    ds18b20_write_byte(saltarRomDS18B20);
    ds18b20_write_byte(LeerMemoriaDS18B20);

    for (uint8_t i = 0; i < 9; i++)
        data[i] = ds18b20_read_byte();

    temp_raw = (data[1] << 8) | data[0];
    ds18b20_temperatura = temp_raw / 16.0f; // Conversión según escalado estándar del integrado

    // Lanza de inmediato la orden de cálculo para el siguiente ciclo de muestreo
    DS18B20_StartConversion();
    return 1; 
}

// =============================================================================
// MODULO 5: CAPA DE INTERFAZ GRÁFICA (UI) - MODULARIZADA
// =============================================================================
void UI_Mostrar_Mensajes_Fijos(void) {
    // Configurar rótulos permanentes en LCD 1 (Módulo del NTC)
    LCD_XY(1, 1, 1);
    LCD_Cadena("  SENSADO NTC 10K   ", 1);
    LCD_XY(1, 2, 1);
    LCD_Cadena("====================", 1);
    
    // Configurar rótulos permanentes en LCD 2 (Módulo de Referencia DS18B20)
    LCD_XY(1, 1, 2);
    LCD_Cadena(" REF. CALIBRADA LAB ", 2);
    LCD_XY(1, 2, 2);
    LCD_Cadena("====================", 2);
    LCD_XY(1, 3, 2);
    LCD_Cadena("DS18B20: ", 2);
}

void UI_Actualizar_Pantalla_NTC(float temp_ntc) {
    char buffer_texto[20];
    
    // Desplegar la temperatura calculada mediante Steinhart-Hart
    sprintf(buffer_texto, "Temp NTC: %.2f %cC ", temp_ntc, 0xDF);
    LCD_XY(1, 3, 1);
    LCD_Cadena(buffer_texto, 1);
    
    // Desplegar las variables del divisor para la defensa matemática del proyecto
    sprintf(buffer_texto, "V:%.2fV  Res:%.0fR   ", v_out, r_ntc);
    LCD_XY(1, 4, 1);
    LCD_Cadena(buffer_texto, 1);
}

void UI_Actualizar_Pantalla_DS18B20(void) {
    char buffer_texto[20];

    // Procesa y escribe de forma asíncrona en la pantalla 2
    if (DS18B20_ReadTemperature()) {  
        sprintf(buffer_texto, "%.2f %cC  ", ds18b20_temperatura, 0xDF);
        LCD_XY(10, 3, 2); 
        LCD_Cadena(buffer_texto, 2);
    }
}