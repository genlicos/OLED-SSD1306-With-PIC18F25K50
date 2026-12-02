/******************************************************************************
 * Projeto: Display OLED 0,96" 128x64 com SSD1306 pelo I2C
 * Autor: Elison Nogueira - elison3@gmail.com
 * Data de Criação: 01/12/2026
 * Versão: 1.0
 * Plataforma: PIC18F25K50 (Microchip)
 * Compilador: mikroC Pro for PIC v7.6.0
 *
 * Descrição:
 * Exemplo didático do display OLED de 0,96" (128x64, controlador SSD1306)
 * ligado ao PIC pelo I2C a 400 kHz. A biblioteca oled_ssd1306 escreve texto
 * direto na memória do display, sem guardar a tela no PIC: o exemplo mostra
 * texto normal, uma contagem em letra grande, uma barra que enche e o
 * símbolo de grau.
 *
 * Hardware Necessário:
 * - Microcontrolador PIC18F25K50 (48 MHz: cristal 16 MHz + PLL 3x)
 * - Módulo OLED 0,96" I2C com SSD1306 (pinos GND, VCC, SCL, SDA)
 * - Resistores de pull-up de 4,7 kOhm no SDA e no SCL (se o módulo não
 *   tiver)
 * - Fonte de alimentação 5V
 *
 * Funcionalidades:
 * - Detecta o display pelo ACK do I2C (sem resposta: para no início)
 * - Texto 5x7 em 8 linhas de 21 caracteres
 * - Contagem de 0 a 65535 em letra grande (2x), a cada 100 ms
 * - Barra de 0 a 127 pixels que acompanha a contagem
 * - Símbolo de grau ("°") na fonte, para temperaturas
 *
 * Referências:
 * - Datasheet PIC18F25K50 (DS30000684B)
 * - Datasheet SSD1306 (Solomon Systech, rev. 1.1)
 * - Documentação do MikroC Pro for PIC
 *
 * Configurações dos Registradores iniciais (.cfg do projeto; significado dos
 * bits conferido no Defs\P18F25K50.mlk e no datasheet, seção 26):
 * - CONFIG1L : $300000 : 0x0023  Clock da CPU
 *     PLLSEL = 1 (PLL multiplica por 3: 16 MHz x 3 = 48 MHz)
 *     CFGPLLEN = 1 (PLL ligado) · CPUDIV = 00 (CPU sem divisor: 48 MHz)
 *     LS48MHZ = 1 (USB low-speed com divisor 8; sem uso aqui)
 * - CONFIG1H : $300001 : 0x0002  Oscilador
 *     FOSC = 0010 (cristal HS de 16 a 25 MHz, alta potência)
 *     PCLKEN = 0 (oscilador primário controlado por software; o programa
 *     não o desliga) · FCMEN = 0 (sem monitor de falha do clock)
 *     IESO = 0 (sem troca automática para o oscilador interno)
 * - CONFIG2L : $300002 : 0x0046  Reset por alimentação
 *     nPWRTEN = 0 (temporizador de partida ligado: segura o reset por
 *     ~64 ms enquanto a fonte estabiliza)
 *     BOREN = 11 (brown-out sempre ligado) · BORV = 00 (reset abaixo de
 *     2,85 V: a 48 MHz o PIC exige de 2,7 a 5,5 V, datasheet Fig. 29-2)
 *     nLPBOR = 1 (brown-out de baixo consumo desligado)
 * - CONFIG2H : $300003 : 0x003C  Watchdog
 *     WDTEN = 00 (watchdog desligado) · WDTPS = 1111 (1:32768, sem uso)
 * - CONFIG3H : $300005 : 0x00C1  Função dos pinos
 *     CCP2MX = 1 (CCP2 no RC1) · PBADEN = 0 (RB0-RB4 digitais no reset:
 *     RB0/RB1 são o SDA/SCL) · T3CMX = 0 (T3CKI no RB5) · SDOMX = 1 (SDO
 *     no RB3; só vale no modo SPI, sem uso) · MCLRE = 1 (RE3 = MCLR)
 * - CONFIG4L : $300006 : 0x0081  Programação e depuração
 *     STVREN = 1 (reset no estouro da pilha) · LVP = 0 (gravação só em
 *     alta tensão: RB5 fica livre) · ICPRT = 0 (sem porta ICD dedicada)
 *     XINST = 0 (conjunto de instruções normal, exigido pelo mikroC)
 *     DEBUG = 1 (depuração em circuito desligada)
 * - CONFIG5L : $300008 : 0x000F  CP0-CP3 = 1 (memória de programa sem
 *     proteção contra leitura: o .hex pode ser lido pelo gravador)
 * - CONFIG5H : $300009 : 0x00C0  CPB = 1, CPD = 1 (bloco de boot e EEPROM
 *     sem proteção contra leitura)
 * - CONFIG6L : $30000A : 0x000F  WRT0-WRT3 = 1 (memória de programa sem
 *     proteção contra escrita)
 * - CONFIG6H : $30000B : 0x00E0  WRTC, WRTB, WRTD = 1 (configuração, boot
 *     e EEPROM sem proteção contra escrita)
 * - CONFIG7L : $30000C : 0x000F  EBTR0-EBTR3 = 1 (leitura por tabela
 *     liberada entre blocos)
 * - CONFIG7H : $30000D : 0x0040  EBTRB = 1 (idem para o bloco de boot)
 *
 * Última Modificação:
 * 01/12/2026 - Versão inicial
 *****************************************************************************/

// Incluindo bibliotecas
#include "bibis/oled_ssd1306.h"                                                 // Biblioteca própria do OLED SSD1306

// Variáveis globais
unsigned int contagem;                                                          // Valor mostrado em letra grande
char texto[6];                                                                  // Contagem em texto (5 dígitos + fim)

// Configura pinos, I2C e o display
void inicializar_sistema() {
    // Configura pinos como digitais
    ANSELA = 0;                                                                 // Configura PORTA como digital
    ANSELB = 0;                                                                 // PORTB digital (RB0/RB1 = SDA/SCL do I2C)
    ANSELC = 0;                                                                 // Configura PORTC como digital

    // Inicializa comunicação I2C
    I2C1_Init(400000);                                                          // I2C a 400 kHz (modo rápido do SSD1306)
    delay_ms(100);                                                              // Aguarda o display ligar

    // Inicializa o display
    if(!oled_iniciar()) {                                                       // Sem ACK no endereço 0x78
        while(1);                                                               // Trava: confira os fios e o endereço
    }
}

// Escreve o que não muda na tela
void tela_fixa() {
    oled_texto(1, 1, "OLED SSD1306 I2C");                                       // Linha 1
    oled_texto(2, 1, "PIC18F25K50 48 MHz");                                     // Linha 2
    oled_texto(3, 1, "Contagem:");                                              // Linha 3 (a contagem vai na 4 e 5)
    oled_texto(8, 1, "Simbolo de grau: 25°C");                                  // Linha 8
}

// Função principal
void main() {
    // Inicializacao
    inicializar_sistema();                                                      // Configura o hardware
    tela_fixa();                                                                // Textos fixos
    contagem = 0;                                                               // A RAM não é zerada na partida

    // Loop principal
    while(1) {                                                                  // Repete indefinidamente
        WordToStr(contagem, texto);                                             // 5 dígitos alinhados à direita
        oled_texto_grande(4, 3, texto);                                         // Linhas 4 e 5, a partir da coluna grande 3
        oled_barra(6, contagem & 0x7F);                                         // Barra de 0 a 127 pixels na linha 6
        contagem++;                                                             // Próximo valor
        delay_ms(100);                                                          // Aguarda 100 ms
    }
}
