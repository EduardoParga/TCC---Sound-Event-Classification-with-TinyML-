#include <TCC_inferencing.h>   

#define MIC_PIN 4 

float *audio_buffer;    
unsigned long sampling_period_us; 

void setup() {
    Serial.begin(115200);
    while (!Serial); 
    
    Serial.println("\n=========================================");
    Serial.println("    SISTEMA ASSISTIVO TINYML - PROTOCOLO ");
    Serial.println("=========================================");

    analogReadResolution(12);

    sampling_period_us = round(1000000 * (1.0 / EI_CLASSIFIER_FREQUENCY));
    
    audio_buffer = (float*)malloc(EI_CLASSIFIER_RAW_SAMPLE_COUNT * sizeof(float));
    if (audio_buffer == NULL) {
        Serial.println("🛑 Erro crítico: Sem RAM!");
        while(1); 
    }

    Serial.println("✅ Inteligência Artificial Pronta. Monitorando...");
}

void loop() {
    double soma_sinal = 0;
    int valor_maximo = 0;
    int valor_minimo = 4095;

    for (int i = 0; i < EI_CLASSIFIER_RAW_SAMPLE_COUNT; i++) {
        unsigned long tempo_inicial = micros();
        int raw_mic = analogRead(MIC_PIN); 
        audio_buffer[i] = (float)raw_mic;  
        soma_sinal += raw_mic;             

        if (raw_mic > valor_maximo) valor_maximo = raw_mic;
        if (raw_mic < valor_minimo) valor_minimo = raw_mic;

        while (micros() - tempo_inicial < sampling_period_us) {
        }
    }

    int volume_ambiente = valor_maximo - valor_minimo;

    // Se o volume for MAIOR que 2100, aciona a Inteligência Artificial
    if (volume_ambiente > 2100) { 
        
        // AVISA NO TERMINAL QUE O SOM PASSOU DO CORTE E A IA ASSUMIU
        Serial.print("\n🔊 Som Alto Detectado (Volume: ");
        Serial.print(volume_ambiente);
        Serial.println(") -> Analisando com IA...");

        float media_silencio = soma_sinal / EI_CLASSIFIER_RAW_SAMPLE_COUNT;
        for (int i = 0; i < EI_CLASSIFIER_RAW_SAMPLE_COUNT; i++) {
            audio_buffer[i] = (audio_buffer[i] - media_silencio) * 0.2; 
        }

        signal_t signal;
        numpy::signal_from_buffer(audio_buffer, EI_CLASSIFIER_RAW_SAMPLE_COUNT, &signal);
        
        ei_impulse_result_t result = { 0 };
        if (run_classifier(&signal, &result, false) == EI_IMPULSE_OK) {
            
            bool achou_classe_valida = false; 

            for (uint16_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
                
                if (result.classification[i].value > 0.80) {
                    achou_classe_valida = true; 
                    
                    if (strcmp(result.classification[i].label, "speech") == 0) {
                        Serial.print("🗣️ Filtro Ativo: Conversa detectada (");
                        Serial.print(result.classification[i].value * 100.0, 1);
                        Serial.println("%). Alerta ignorado com sucesso!\n");
                    } 
                    else if (strcmp(result.classification[i].label, "sirene") == 0) {
                        Serial.print("🚨 ALERTA CRÍTICO: [SIRENE] DETECTADA (");
                        Serial.print(result.classification[i].value * 100.0, 1); 
                        Serial.println("%) -> 3 PULSOS LONGOS!\n");
                    }
                    else if (strcmp(result.classification[i].label, "buzina") == 0) {
                        Serial.print("⚠️ ALERTA ALTO: [BUZINA] DETECTADA (");
                        Serial.print(result.classification[i].value * 100.0, 1); 
                        Serial.println("%)\n");
                    }
                    else if (strcmp(result.classification[i].label, "choro") == 0) {
                        Serial.print("⚠️ ALERTA ALTO: [CHORO DE BEBÊ] DETECTADO (");
                        Serial.print(result.classification[i].value * 100.0, 1); 
                        Serial.println("%)\n");
                    }
                }
            }
            
            // Se a IA processou o som alto mas achou que não era nada importante
            if (achou_classe_valida == false) {
                Serial.println("❌ IA analisou: Ruído não reconhecido ou irrelevante.\n");
            }
        }
    } 
    // Se o volume for IGUAL ou MENOR que 2100, imprime a mensagem de silêncio
    else {
        Serial.print("🤫 Monitorando... Ambiente em Silêncio (Volume: ");
        Serial.print(volume_ambiente);
        Serial.println(")");
    }
    
    delay(10); 
}