#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <cgic.h>

#define MAX_INPUT_LENGTH 100
#define MAX_RESPONSE_SIZE 4096

// Función para sanitizar entrada
void sanitize_input(char *input) {
    if (!input) return;
    
    char *src = input;
    char *dst = input;
    
    while (*src) {
        if (isalnum(*src) || *src == '-' || *src == ' ') {
            *dst++ = *src;
        }
        src++;
    }
    *dst = '\0';
}

// Función para validar entrada
int is_valid_input(const char *input) {
    if (!input || strlen(input) > MAX_INPUT_LENGTH) {
        return 0;
    }
    
    for (int i = 0; input[i]; i++) {
        if (!isalnum(input[i]) && input[i] != '-' && input[i] != ' ') {
            return 0;
        }
    }
    return 1;
}

// Función para escapar JSON
void json_escape(const char *input, char *output, size_t output_size) {
    if (!input || !output || output_size == 0) return;
    
    size_t j = 0;
    for (size_t i = 0; input[i] && j < output_size - 1; i++) {
        switch (input[i]) {
            case '"': 
                if (j + 2 < output_size) { strcpy(&output[j], "\\\""); j += 2; }
                break;
            case '\\': 
                if (j + 2 < output_size) { strcpy(&output[j], "\\\\"); j += 2; }
                break;
            case '\b': 
                if (j + 2 < output_size) { strcpy(&output[j], "\\b"); j += 2; }
                break;
            case '\f': 
                if (j + 2 < output_size) { strcpy(&output[j], "\\f"); j += 2; }
                break;
            case '\n': 
                if (j + 2 < output_size) { strcpy(&output[j], "\\n"); j += 2; }
                break;
            case '\r': 
                if (j + 2 < output_size) { strcpy(&output[j], "\\r"); j += 2; }
                break;
            case '\t': 
                if (j + 2 < output_size) { strcpy(&output[j], "\\t"); j += 2; }
                break;
            default:
                if ((unsigned char)input[i] >= 0x20 && (unsigned char)input[i] <= 0x7E) {
                    output[j++] = input[i];
                }
                break;
        }
    }
    output[j] = '\0';
}

// Función para procesar búsqueda de Pokémon
void process_pokemon_search(const char *query, char *response) {
    if (!query || !response) return;
    
    char sanitized_query[MAX_INPUT_LENGTH * 2] = {0};
    json_escape(query, sanitized_query, sizeof(sanitized_query));
    
    snprintf(response, MAX_RESPONSE_SIZE,
        "{"
        "\"status\": \"success\","
        "\"query\": \"%s\","
        "\"type\": \"pokemon\","
        "\"display\": \"Búsqueda segura para Pokémon: %s\","
        "\"timestamp\": %ld"
        "}",
        sanitized_query, sanitized_query, time(NULL));
}

// Función para procesar búsqueda de habilidad
void process_ability_search(const char *query, char *response) {
    if (!query || !response) return;
    
    char sanitized_query[MAX_INPUT_LENGTH * 2] = {0};
    json_escape(query, sanitized_query, sizeof(sanitized_query));
    
    snprintf(response, MAX_RESPONSE_SIZE,
        "{"
        "\"status\": \"success\","
        "\"query\": \"%s\","
        "\"type\": \"ability\","
        "\"display\": \"Búsqueda segura para habilidad: %s\","
        "\"timestamp\": %ld"
        "}",
        sanitized_query, sanitized_query, time(NULL));
}

int cgiMain() {
    // Establecer headers de seguridad
    cgiHeaderContentType("application/json");
    
    // Headers de seguridad HTTP
    fprintf(cgiOut, "X-Content-Type-Options: nosniff\n");
    fprintf(cgiOut, "X-Frame-Options: DENY\n");
    fprintf(cgiOut, "X-XSS-Protection: 1; mode=block\n");
    fprintf(cgiOut, "Content-Security-Policy: default-src 'self'\n");
    
    // Buffer para la respuesta
    char response[MAX_RESPONSE_SIZE] = {0};
    
    // Obtener parámetros de forma segura
    char query[MAX_INPUT_LENGTH + 1] = {0};
    char search_type[20] = {0};
    
    // Leer parámetros con longitud limitada
    cgiFormStringNoNewlines("q", query, sizeof(query));
    cgiFormStringNoNewlines("type", search_type, sizeof(search_type));
    
    // Validar entrada
    if (!is_valid_input(query)) {
        snprintf(response, sizeof(response),
            "{"
            "\"status\": \"error\","
            "\"message\": \"Entrada inválida. Solo se permiten letras, números, espacios y guiones (máximo %d caracteres).\""
            "}",
            MAX_INPUT_LENGTH);
        fprintf(cgiOut, "%s\n", response);
        return 0;
    }
    
    // Sanitizar entrada
    sanitize_input(query);
    
    // Procesar según el tipo de búsqueda
    if (strcmp(search_type, "ability") == 0) {
        process_ability_search(query, response);
    } else {
        // Default a búsqueda de Pokémon
        process_pokemon_search(query, response);
    }
    
    // Enviar respuesta
    fprintf(cgiOut, "%s\n", response);
    
    return 0;
}

// Función principal para testing standalone
#ifdef TEST_STANDALONE
int main() {
    printf("Content-type: application/json\n\n");
    
    char response[MAX_RESPONSE_SIZE] = {0};
    process_pokemon_search("pikachu", response);
    printf("%s\n", response);
    
    return 0;
}
#endif