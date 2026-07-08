#include "LIBRERIA.h"

//-------------------------------------------------------------------------------
// ARCHIVO PRINCIPAL - EVALUACIÓN EXPERIMENTAL DE SENSORES DE TEMPERATURA
//-------------------------------------------------------------------------------

void main(void) {
    unsigned int valor_adc = 0;
    float temp_calculada_ntc = 0.0;
    
    // 1. Inicialización de periféricos y controladores de pantallas
    init_sistema();   
    LCD_Init(1);       // Canal físico del Termistor NTC
    LCD_Init(2);       // Canal físico del Termistor Digital DS18B20
    
    // 2. Imprimir marcos gráficos estáticos 
    UI_Mostrar_Mensajes_Fijos();
    
    // 3. Configuración inicial asíncrona del sensor patrón
    DS18B20_Inicializar_Asincrono();
    
    while(1) {
        // --- ADQUISICIÓN Y PROCESAMIENTO ANALÓGICO (NTC) ---
        valor_adc = leer_ADC();
        temp_calculada_ntc = calcular_temperatura(valor_adc);
        
        // --- CONTROL COHESIVO DE INTERFACES DE USUARIO ---
        UI_Actualizar_Pantalla_NTC(temp_calculada_ntc);
        UI_Actualizar_Pantalla_DS18B20();
        
        // --- TEMPORIZACIÓN DE NITIDEZ DE CRISTAL LÍQUIDO ---
        __delay_ms(250); 
    }
}