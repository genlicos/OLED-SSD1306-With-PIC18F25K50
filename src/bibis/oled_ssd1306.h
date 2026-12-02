/******************************************************************************
 * Biblioteca: OLED SSD1306 I2C (oled_ssd1306.h)
 * Autor: Elison Nogueira
 * Data: 01/12/2026
 *
 * Descrição:
 * Interface para o display OLED de 0,96" (128x64 pixels, controlador
 * SSD1306) ligado pelo I2C. Escreve texto direto na memória do display,
 * sem buffer de tela no PIC (quase nenhuma RAM): 8 linhas de 21 caracteres
 * (fonte 5x7) ou 4 linhas de 10 caracteres em letra grande (2x). Também
 * desenha uma barra horizontal, ajusta o contraste, liga/desliga e inverte
 * as cores da tela.
 *
 * Dependências:
 * - Biblioteca I2C do mikroC PRO for PIC (I2C1_*), iniciada antes
 *   (I2C1_Init até 400 kHz)
 * - Módulo OLED 0,96" SSD1306 I2C (endereço 0x3C = 0x78 na escrita)
 *
 * Limitações:
 * - Sem buffer de tela: não desenha pixel solto nem mistura texto e
 *   gráfico na mesma faixa de 8 pixels (cada escrita troca a faixa toda
 *   naquelas colunas)
 * - Fonte só com ASCII (0x20 a 0x7E) e o símbolo de grau; sem acentos
 * - Módulos de 1,3" com SH1106 têm a memória deslocada em 2 colunas:
 *   esta biblioteca é só para o SSD1306 (e o SSD1315, compatível)
 *****************************************************************************/

#ifndef OLED_SSD1306_H
#define OLED_SSD1306_H                                                          // Evita inclusão duplicada

// Endereço do módulo (7 bits 0x3C deslocado: escrita = 0x78)
#define OLED_ENDERECO       0x78                                                // 0x7A se o resistor do verso estiver em 0x3D

// Tamanho da tela
#define OLED_LINHAS         8                                                   // Linhas de texto (páginas de 8 pixels)
#define OLED_COLUNAS        21                                                  // Caracteres por linha (6 pixels cada)
#define OLED_LARGURA        128                                                 // Pixels na horizontal

// Protótipos das funções
unsigned short oled_iniciar(void);                                              // Configura; 1 = display respondeu
void oled_limpar(void);                                                         // Apaga a tela inteira
void oled_texto(unsigned short linha, unsigned short coluna, char *texto);      // Texto 5x7
void oled_texto_grande(unsigned short linha, unsigned short coluna,             // Texto 2x
                       char *texto);
void oled_barra(unsigned short linha, unsigned short valor);                    // Barra de 0 a 128 pixels
void oled_contraste(unsigned short valor);                                      // Brilho de 0 a 255
void oled_ligar(unsigned short liga);                                           // 1 = acende, 0 = apaga (guarda a imagem)
void oled_inverter(unsigned short inverte);                                     // 1 = cores invertidas

#endif
