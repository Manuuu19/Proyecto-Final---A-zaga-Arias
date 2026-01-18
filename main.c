#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUM_ZONAS 5
#define DIAS_HISTORIA 30
#define LIMITE_CO2 100.0
#define LIMITE_SO2 50.0
#define LIMITE_NO2 40.0
#define LIMITE_PM25 25.0

typedef struct {
    char nombre[50];
    float co2;
    float so2;
    float no2;
    float pm25;
    float temperatura;
    float velocidad_viento;
    float humedad;
    float historial[DIAS_HISTORIA];
    float nivel_predicho;
} Zona;

void cargarDatos(Zona zonas[]);
void guardarDatos(Zona zonas[]);
void ingresarDatosActuales(Zona *z);
void calcularPrediccion(Zona *z);
void verificarAlertas(Zona z);
void generarRecomendaciones(Zona z);
void generarReporte(Zona zonas[]);
float calcularPromedioHistorico(float historial[]);

int main() {
    Zona zonas[NUM_ZONAS];
    int opcion;
    int i;
    int j;

    FILE *archivo = fopen("datos_historicos.bin", "rb");
    if (archivo) {
        fread(zonas, sizeof(Zona), NUM_ZONAS, archivo);
        fclose(archivo);
    } else {
        for(i = 0; i < NUM_ZONAS; i++) {
            sprintf(zonas[i].nombre, "Zona Urbana %d", i + 1);
            zonas[i].co2 = 0; zonas[i].so2 = 0; zonas[i].no2 = 0; zonas[i].pm25 = 0;
            for(j=0; j<DIAS_HISTORIA; j++) zonas[i].historial[j] = 0;
        }
    }

    do {
        printf("\n--- SISTEMA DE GESTION DE CALIDAD DEL AIRE ---\n");
        printf("1. Ingresar datos actuales de las zonas\n");
        printf("2. Calcular predicciones y ver alertas\n");
        printf("3. Generar reporte y recomendaciones\n");
        printf("4. Guardar y Salir\n");
        printf("Seleccione una opcion: ");
        scanf("%d", &opcion);

        switch(opcion) {
            case 1:
                for(i = 0; i < NUM_ZONAS; i++) {
                    printf("\n--- %s ---\n", zonas[i].nombre);
                    ingresarDatosActuales(&zonas[i]);
                }
                break;
            case 2:
                for(i = 0; i < NUM_ZONAS; i++) {
                    calcularPrediccion(&zonas[i]);
                    printf("\nAnalizando %s...\n", zonas[i].nombre);
                    verificarAlertas(zonas[i]);
                }
                break;
            case 3:
                generarReporte(zonas);
                printf("\nReporte 'reporte_contaminacion.txt' generado con exito.\n");
                for(i = 0; i < NUM_ZONAS; i++) {
                    generarRecomendaciones(zonas[i]);
                }
                break;
            case 4:
                guardarDatos(zonas);
                printf("Datos guardados. Saliendo...\n");
                break;
            default:
                printf("Opcion no valida.\n");
        }
    } while(opcion != 4);

    return 0;
}

void ingresarDatosActuales(Zona *z) {
    int i;
    printf("Ingrese CO2 actual: ");
    scanf("%f", &z->co2);
    printf("Ingrese SO2 actual: ");
    scanf("%f", &z->so2);
    printf("Ingrese NO2 actual: ");
    scanf("%f", &z->no2);
    printf("Ingrese PM2.5 actual: ");
    scanf("%f", &z->pm25);
    
    printf("Ingrese Temperatura (C): ");
    scanf("%f", &z->temperatura);
    printf("Ingrese Viento (km/h): ");
    scanf("%f", &z->velocidad_viento);
    printf("Ingrese Humedad (%%): ");
    scanf("%f", &z->humedad);

    for(i = DIAS_HISTORIA - 1; i > 0; i--) {
        z->historial[i] = z->historial[i-1];
    }
    z->historial[0] = (z->co2 + z->so2 + z->no2 + z->pm25) / 4.0; 
}

void calcularPrediccion(Zona *z) {
    float promedio_hist = calcularPromedioHistorico(z->historial);
    float nivel_actual = (z->co2 + z->so2 + z->no2 + z->pm25) / 4.0;
    
    float prediccion_base = (nivel_actual * 0.6) + (promedio_hist * 0.4);

    if (z->velocidad_viento < 5.0) {
        prediccion_base *= 1.15;
    }
    if (z->humedad > 80.0) {
        prediccion_base *= 0.90;
    }

    z->nivel_predicho = prediccion_base;
}

float calcularPromedioHistorico(float historial[]) {
    float suma = 0;
    int i;
    for(i = 0; i < DIAS_HISTORIA; i++) {
        suma += historial[i];
    }
    return suma / DIAS_HISTORIA;
}

void verificarAlertas(Zona z) {
    int alerta = 0;
    printf("-> Estado Actual: ");
    if (z.co2 > LIMITE_CO2) { printf("[ALERTA CO2] "); alerta = 1; }
    if (z.so2 > LIMITE_SO2) { printf("[ALERTA SO2] "); alerta = 1; }
    if (z.no2 > LIMITE_NO2) { printf("[ALERTA NO2] "); alerta = 1; }
    if (z.pm25 > LIMITE_PM25) { printf("[ALERTA PM2.5] "); alerta = 1; }
    
    if (alerta == 0) printf("Normal.");
    
    printf("\n-> Prediccion 24h (Nivel General): %.2f ", z.nivel_predicho);
    if (z.nivel_predicho > 50.0) {
        printf("!!! PELIGRO: Se prevee superar limites en 24h !!!\n");
    } else {
        printf("(Niveles estables)\n");
    }
}

void generarRecomendaciones(Zona z) {
    printf("\n--- Recomendaciones para %s ---\n", z.nombre);
    int problema = 0;
    
    if (z.nivel_predicho > 50.0 || z.pm25 > LIMITE_PM25) {
        printf("- RECOMENDACION: Restringir trafico vehicular en la zona.\n");
        printf("- RECOMENDACION: Suspender actividades deportivas al aire libre.\n");
        problema = 1;
    }
    
    if (z.so2 > LIMITE_SO2) {
        printf("- RECOMENDACION: Revision urgente de industrias cercanas (Posible quema de combustible).\n");
        problema = 1;
    }

    if (problema == 0) {
        printf("- Mantener monitoreo regular. Calidad del aire aceptable.\n");
    }
}

void guardarDatos(Zona zonas[]) {
    FILE *archivo = fopen("datos_historicos.bin", "wb");
    if (archivo == NULL) {
        printf("Error al guardar el archivo.\n");
        return;
    }
    fwrite(zonas, sizeof(Zona), NUM_ZONAS, archivo);
    fclose(archivo);
}

void generarReporte(Zona zonas[]) {
    int i;
    FILE *archivo = fopen("reporte_contaminacion.txt", "w");
    if (archivo == NULL) {
        printf("Error al crear el reporte.\n");
        return;
    }

    fprintf(archivo, "REPORTE DE CALIDAD DEL AIRE\n");
    fprintf(archivo, "===========================\n");
    
    for(i = 0; i < NUM_ZONAS; i++) {
        fprintf(archivo, "ZONA: %s\n", zonas[i].nombre);
        fprintf(archivo, "  CO2: %.2f | SO2: %.2f | NO2: %.2f | PM2.5: %.2f\n", 
                zonas[i].co2, zonas[i].so2, zonas[i].no2, zonas[i].pm25);
        fprintf(archivo, "  Clima -> Temp: %.1f C, Viento: %.1f km/h, Humedad: %.1f%%\n",
                zonas[i].temperatura, zonas[i].velocidad_viento, zonas[i].humedad);
        fprintf(archivo, "  Prediccion 24h (Nivel General): %.2f\n", zonas[i].nivel_predicho);
        fprintf(archivo, "---------------------------\n");
    }
    fclose(archivo);
}