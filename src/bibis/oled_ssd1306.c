/******************************************************************************
 * Biblioteca: OLED SSD1306 I2C (oled_ssd1306.c)
 * Autor: Elison Nogueira
 * Data: 01/12/2026
 *
 * Descrição:
 * Implementação do display OLED 128x64 com SSD1306 pelo I2C, em modo texto.
 * A memória do SSD1306 (GDDRAM) tem 8 páginas de 128 colunas; cada byte
 * escrito acende 8 pixels em pé (bit 0 em cima). Com o endereçamento
 * horizontal (comando 0x20, 0x00), abre-se uma janela a partir da página e
 * da coluna (comandos 0x21 e 0x22) e os bytes seguintes vão para a direita,
 * passando para a página de baixo no fim da linha: um caractere da fonte
 * 5x7 são 5 bytes mais 1 de espaço. Toda transação I2C começa com o endereço e um byte de
 * controle: 0x00 = seguem comandos, 0x40 = seguem dados (datasheet SSD1306,
 * seção 8.1.5, I2C-bus Write data).
 *
 * Dependências:
 * - Biblioteca I2C do mikroC PRO for PIC (I2C1_*)
 * - Módulo OLED 0,96" SSD1306 I2C (endereço 0x78)
 *
 * Limitações:
 * - Apenas escrita (o SSD1306 no I2C não deixa ler a memória)
 * - Texto que passa da coluna 128 continua na linha de baixo
 *****************************************************************************/

#include "oled_ssd1306.h"                                                       // Protótipos e endereço

#define OLED_COMANDOS       0x00                                                // Byte de controle: seguem comandos (D/C# = 0)
#define OLED_DADOS          0x40                                                // Byte de controle: seguem dados da GDDRAM (D/C# = 1)
#define GRAU_CP1252         0xB0                                                // "°" no Windows-1252 (fontes do mikroC)
#define GRAU_FONTE          0x7F                                                // Posição do "°" na fonte (no lugar do DEL)

// Comandos de inicialização (datasheet SSD1306 rev. 1.1, seção 10.1, um
// item por comando); a bomba de carga (8Dh, 14h antes do AFh) vem do
// application note do SSD1306 (rev. 0.4, seção 2.1, no fim do datasheet)
const char OLED_INICIO[] = {
    0xAE,                                                                       // Display desligado durante a configuração
    0xD5, 0x80,                                                                 // Clock: divisor 1, oscilador no padrão
    0xA8, 0x3F,                                                                 // Multiplex de 64 linhas (tela de 64 pixels)
    0xD3, 0x00,                                                                 // Sem deslocamento vertical
    0x40,                                                                       // Linha 0 da memória no topo da tela
    0x8D, 0x14,                                                                 // Bomba de carga ligada (o módulo só recebe VCC)
    0x20, 0x00,                                                                 // Endereçamento horizontal
    0xA1,                                                                       // Coluna 127 no SEG0: texto da esquerda para a direita
    0xC8,                                                                       // Varredura das linhas de baixo para cima (tela em pé)
    0xDA, 0x12,                                                                 // Pinos COM alternados (tela de 128x64)
    0x81, 0xCF,                                                                 // Contraste
    0xD9, 0xF1,                                                                 // Pré-carga (com a bomba de carga interna)
    0xDB, 0x40,                                                                 // Tensão VCOMH
    0xA4,                                                                       // Mostra a memória (0xA5 acenderia tudo)
    0xA6,                                                                       // Cores normais (0xA7 = invertidas)
    0xAF                                                                        // Display ligado
};

// Fonte 5x7, ASCII de 0x20 (espaço) a 0x7E, mais o "°" em 0x7F: 5 bytes por
// caractere, um por coluna, bit 0 = pixel de cima
const char FONTE_5X7[96 * 5] = {
    0x00, 0x00, 0x00, 0x00, 0x00,                                               // 0x20 espaço
    0x00, 0x00, 0x5F, 0x00, 0x00,                                               // 0x21 !
    0x00, 0x07, 0x00, 0x07, 0x00,                                               // 0x22 "
    0x14, 0x7F, 0x14, 0x7F, 0x14,                                               // 0x23 #
    0x24, 0x2A, 0x7F, 0x2A, 0x12,                                               // 0x24 $
    0x23, 0x13, 0x08, 0x64, 0x62,                                               // 0x25 %
    0x36, 0x49, 0x55, 0x22, 0x50,                                               // 0x26 &
    0x00, 0x05, 0x03, 0x00, 0x00,                                               // 0x27 '
    0x00, 0x1C, 0x22, 0x41, 0x00,                                               // 0x28 (
    0x00, 0x41, 0x22, 0x1C, 0x00,                                               // 0x29 )
    0x08, 0x2A, 0x1C, 0x2A, 0x08,                                               // 0x2A *
    0x08, 0x08, 0x3E, 0x08, 0x08,                                               // 0x2B +
    0x00, 0x50, 0x30, 0x00, 0x00,                                               // 0x2C ,
    0x08, 0x08, 0x08, 0x08, 0x08,                                               // 0x2D -
    0x00, 0x60, 0x60, 0x00, 0x00,                                               // 0x2E .
    0x20, 0x10, 0x08, 0x04, 0x02,                                               // 0x2F /
    0x3E, 0x51, 0x49, 0x45, 0x3E,                                               // 0x30 0
    0x00, 0x42, 0x7F, 0x40, 0x00,                                               // 0x31 1
    0x42, 0x61, 0x51, 0x49, 0x46,                                               // 0x32 2
    0x21, 0x41, 0x45, 0x4B, 0x31,                                               // 0x33 3
    0x18, 0x14, 0x12, 0x7F, 0x10,                                               // 0x34 4
    0x27, 0x45, 0x45, 0x45, 0x39,                                               // 0x35 5
    0x3C, 0x4A, 0x49, 0x49, 0x30,                                               // 0x36 6
    0x01, 0x71, 0x09, 0x05, 0x03,                                               // 0x37 7
    0x36, 0x49, 0x49, 0x49, 0x36,                                               // 0x38 8
    0x06, 0x49, 0x49, 0x29, 0x1E,                                               // 0x39 9
    0x00, 0x36, 0x36, 0x00, 0x00,                                               // 0x3A :
    0x00, 0x56, 0x36, 0x00, 0x00,                                               // 0x3B ;
    0x08, 0x14, 0x22, 0x41, 0x00,                                               // 0x3C <
    0x14, 0x14, 0x14, 0x14, 0x14,                                               // 0x3D =
    0x00, 0x41, 0x22, 0x14, 0x08,                                               // 0x3E >
    0x02, 0x01, 0x51, 0x09, 0x06,                                               // 0x3F ?
    0x32, 0x49, 0x79, 0x41, 0x3E,                                               // 0x40 @
    0x7E, 0x11, 0x11, 0x11, 0x7E,                                               // 0x41 A
    0x7F, 0x49, 0x49, 0x49, 0x36,                                               // 0x42 B
    0x3E, 0x41, 0x41, 0x41, 0x22,                                               // 0x43 C
    0x7F, 0x41, 0x41, 0x22, 0x1C,                                               // 0x44 D
    0x7F, 0x49, 0x49, 0x49, 0x41,                                               // 0x45 E
    0x7F, 0x09, 0x09, 0x09, 0x01,                                               // 0x46 F
    0x3E, 0x41, 0x49, 0x49, 0x7A,                                               // 0x47 G
    0x7F, 0x08, 0x08, 0x08, 0x7F,                                               // 0x48 H
    0x00, 0x41, 0x7F, 0x41, 0x00,                                               // 0x49 I
    0x20, 0x40, 0x41, 0x3F, 0x01,                                               // 0x4A J
    0x7F, 0x08, 0x14, 0x22, 0x41,                                               // 0x4B K
    0x7F, 0x40, 0x40, 0x40, 0x40,                                               // 0x4C L
    0x7F, 0x02, 0x0C, 0x02, 0x7F,                                               // 0x4D M
    0x7F, 0x04, 0x08, 0x10, 0x7F,                                               // 0x4E N
    0x3E, 0x41, 0x41, 0x41, 0x3E,                                               // 0x4F O
    0x7F, 0x09, 0x09, 0x09, 0x06,                                               // 0x50 P
    0x3E, 0x41, 0x51, 0x21, 0x5E,                                               // 0x51 Q
    0x7F, 0x09, 0x19, 0x29, 0x46,                                               // 0x52 R
    0x46, 0x49, 0x49, 0x49, 0x31,                                               // 0x53 S
    0x01, 0x01, 0x7F, 0x01, 0x01,                                               // 0x54 T
    0x3F, 0x40, 0x40, 0x40, 0x3F,                                               // 0x55 U
    0x1F, 0x20, 0x40, 0x20, 0x1F,                                               // 0x56 V
    0x3F, 0x40, 0x38, 0x40, 0x3F,                                               // 0x57 W
    0x63, 0x14, 0x08, 0x14, 0x63,                                               // 0x58 X
    0x07, 0x08, 0x70, 0x08, 0x07,                                               // 0x59 Y
    0x61, 0x51, 0x49, 0x45, 0x43,                                               // 0x5A Z
    0x00, 0x7F, 0x41, 0x41, 0x00,                                               // 0x5B [
    0x02, 0x04, 0x08, 0x10, 0x20,                                               // 0x5C barra invertida
    0x00, 0x41, 0x41, 0x7F, 0x00,                                               // 0x5D ]
    0x04, 0x02, 0x01, 0x02, 0x04,                                               // 0x5E ^
    0x40, 0x40, 0x40, 0x40, 0x40,                                               // 0x5F _
    0x00, 0x01, 0x02, 0x04, 0x00,                                               // 0x60 `
    0x20, 0x54, 0x54, 0x54, 0x78,                                               // 0x61 a
    0x7F, 0x48, 0x44, 0x44, 0x38,                                               // 0x62 b
    0x38, 0x44, 0x44, 0x44, 0x20,                                               // 0x63 c
    0x38, 0x44, 0x44, 0x48, 0x7F,                                               // 0x64 d
    0x38, 0x54, 0x54, 0x54, 0x18,                                               // 0x65 e
    0x08, 0x7E, 0x09, 0x01, 0x02,                                               // 0x66 f
    0x0C, 0x52, 0x52, 0x52, 0x3E,                                               // 0x67 g
    0x7F, 0x08, 0x04, 0x04, 0x78,                                               // 0x68 h
    0x00, 0x44, 0x7D, 0x40, 0x00,                                               // 0x69 i
    0x20, 0x40, 0x44, 0x3D, 0x00,                                               // 0x6A j
    0x7F, 0x10, 0x28, 0x44, 0x00,                                               // 0x6B k
    0x00, 0x41, 0x7F, 0x40, 0x00,                                               // 0x6C l
    0x7C, 0x04, 0x18, 0x04, 0x78,                                               // 0x6D m
    0x7C, 0x08, 0x04, 0x04, 0x78,                                               // 0x6E n
    0x38, 0x44, 0x44, 0x44, 0x38,                                               // 0x6F o
    0x7C, 0x14, 0x14, 0x14, 0x08,                                               // 0x70 p
    0x08, 0x14, 0x14, 0x18, 0x7C,                                               // 0x71 q
    0x7C, 0x08, 0x04, 0x04, 0x08,                                               // 0x72 r
    0x48, 0x54, 0x54, 0x54, 0x20,                                               // 0x73 s
    0x04, 0x3F, 0x44, 0x40, 0x20,                                               // 0x74 t
    0x3C, 0x40, 0x40, 0x20, 0x7C,                                               // 0x75 u
    0x1C, 0x20, 0x40, 0x20, 0x1C,                                               // 0x76 v
    0x3C, 0x40, 0x30, 0x40, 0x3C,                                               // 0x77 w
    0x44, 0x28, 0x10, 0x28, 0x44,                                               // 0x78 x
    0x0C, 0x50, 0x50, 0x50, 0x3C,                                               // 0x79 y
    0x44, 0x64, 0x54, 0x4C, 0x44,                                               // 0x7A z
    0x00, 0x08, 0x36, 0x41, 0x00,                                               // 0x7B {
    0x00, 0x00, 0x7F, 0x00, 0x00,                                               // 0x7C |
    0x00, 0x41, 0x36, 0x08, 0x00,                                               // 0x7D }
    0x08, 0x04, 0x08, 0x10, 0x08,                                               // 0x7E ~
    0x00, 0x06, 0x09, 0x09, 0x06                                                // 0x7F ° (grau)
};

// Abre uma transação: endereço do display e byte de controle (comandos ou
// dados). Devolve 0 se o display respondeu (ACK)
static unsigned short comecar(char controle) {
    unsigned short erro;                                                        // 0 = ACK no endereço

    I2C1_Start();                                                               // Condição de início
    erro = I2C1_Wr(OLED_ENDERECO);                                              // Endereço de escrita
    I2C1_Wr(controle);                                                          // Comandos ou dados a seguir
    return erro;                                                                // 0 = display presente
}

// Envia um comando de um byte
static void comando(char c) {
    comecar(OLED_COMANDOS);                                                     // Seguem comandos
    I2C1_Wr(c);                                                                 // Comando
    I2C1_Stop();                                                                // Fim da transação
}

// Abre a janela da memória a partir da página "pagina" (0 a 7) e da coluna
// "x" (0 a 127) até o canto de baixo à direita
static void posicionar(unsigned short pagina, unsigned short x) {
    comecar(OLED_COMANDOS);                                                     // Seguem comandos
    I2C1_Wr(0x21);                                                              // Faixa de colunas:
    I2C1_Wr(x);                                                                 // de x
    I2C1_Wr(OLED_LARGURA - 1);                                                  // até a 127
    I2C1_Wr(0x22);                                                              // Faixa de páginas:
    I2C1_Wr(pagina);                                                            // da página pedida
    I2C1_Wr(OLED_LINHAS - 1);                                                   // até a 7
    I2C1_Stop();                                                                // Fim da transação
}

// Posição do caractere c na fonte (o que ela não tem vira "?")
static unsigned int indice_fonte(char c) {
    if(c == GRAU_CP1252) {                                                      // "°" escrito no fonte
        c = GRAU_FONTE;                                                         // Último desenho da fonte
    } else if(c < 0x20 || c > 0x7E) {                                           // Controle ou acentuado
        c = '?';                                                                // Sem desenho
    }
    return (unsigned int)(c - 0x20) * 5;                                        // 5 bytes por caractere
}

// Dobra a altura de meia coluna da fonte: com metade = 0, os bits 0 a 3 de b
// (parte de cima da letra), com metade = 1, os bits 4 a 7; cada bit vira 2
static char dobrar(char b, unsigned short metade) {
    char r;                                                                     // Resultado (8 pixels)
    char mascara;                                                               // Par de bits da vez
    unsigned short k;                                                           // Bit

    if(metade) {                                                                // Parte de baixo da letra
        b >>= 4;                                                                // Bits 4 a 7 vão para 0 a 3
    }
    r = 0;                                                                      // Começa apagado
    mascara = 0x03;                                                             // Bits 0 e 1
    for(k = 0; k < 4; k++) {                                                    // Cada bit de b
        if(b & 1) {                                                             // Pixel aceso
            r |= mascara;                                                       // Acende os dois
        }
        b >>= 1;                                                                // Próximo bit
        mascara <<= 2;                                                          // Próximo par
    }
    return r;                                                                   // Meia coluna dobrada
}

// Apaga a tela: 8 páginas de 128 bytes em zero
void oled_limpar(void) {
    unsigned short pagina;                                                      // Faixa de 8 pixels
    unsigned short x;                                                           // Coluna

    for(pagina = 0; pagina < OLED_LINHAS; pagina++) {                           // Cada página
        posicionar(pagina, 0);                                                  // Começo da página
        comecar(OLED_DADOS);                                                    // Seguem dados
        for(x = 0; x < OLED_LARGURA; x++) {                                     // 128 colunas
            I2C1_Wr(0x00);                                                      // 8 pixels apagados
        }
        I2C1_Stop();                                                            // Fim da página
    }
}

// Configura o display e apaga a tela. Devolve 1 se ele respondeu no I2C
unsigned short oled_iniciar(void) {
    unsigned short i;                                                           // Índice da tabela
    unsigned short erro;                                                        // 0 = ACK

    // O modelo do Proteus (OLED12864I2C) ignora a 1ª transação depois do
    // I2C1_Init: este comando vai antes da tabela (no módulo real não muda nada)
    comando(0xAE);                                                              // Display desligado
    erro = comecar(OLED_COMANDOS);                                              // Seguem comandos
    for(i = 0; i < (unsigned short)sizeof(OLED_INICIO); i++) {                  // Tabela inteira
        I2C1_Wr(OLED_INICIO[i]);                                                // Comando ou parâmetro
    }
    I2C1_Stop();                                                                // Fim da transação
    if(erro) {                                                                  // Ninguém no 0x78
        return 0;                                                               // Display ausente
    }
    oled_limpar();                                                              // A memória liga com lixo
    return 1;                                                                   // Pronto
}

// Escreve "texto" na fonte 5x7 a partir da linha "linha" (1 a 8) e da coluna
// "coluna" (1 a 21); a transação de dados é uma só para o texto todo
void oled_texto(unsigned short linha, unsigned short coluna, char *texto) {
    unsigned int i;                                                             // Início do caractere na fonte
    unsigned short k;                                                           // Coluna do caractere

    posicionar(linha - 1, (coluna - 1) * 6);                                    // 6 pixels por caractere
    comecar(OLED_DADOS);                                                        // Seguem dados
    while(*texto) {                                                             // Até o fim do texto
        i = indice_fonte(*texto++);                                             // Desenho do caractere
        for(k = 0; k < 5; k++) {                                                // 5 colunas
            I2C1_Wr(FONTE_5X7[i + k]);                                          // 7 pixels em pé
        }
        I2C1_Wr(0x00);                                                          // Coluna de espaço
    }
    I2C1_Stop();                                                                // Fim da transação
}

// Escreve "texto" em letra grande (2x: 12 x 16 pixels) nas linhas "linha" e
// "linha" + 1 (linha de 1 a 7), a partir da coluna grande "coluna" (1 a 10).
// Cada linha da tela é uma passada: a de cima leva a metade de cima das
// letras, a de baixo a outra metade
void oled_texto_grande(unsigned short linha, unsigned short coluna,
                       char *texto) {
    unsigned short metade;                                                      // 0 = linha de cima, 1 = de baixo
    unsigned int i;                                                             // Início do caractere na fonte
    unsigned short k;                                                           // Coluna do caractere
    char v;                                                                     // Meia coluna dobrada
    char *p;                                                                    // Caractere da vez

    for(metade = 0; metade < 2; metade++) {                                     // Duas linhas da tela
        posicionar(linha - 1 + metade, (coluna - 1) * 12);                      // 12 pixels por letra
        comecar(OLED_DADOS);                                                    // Seguem dados
        p = texto;                                                              // Do começo do texto
        while(*p) {                                                             // Até o fim do texto
            i = indice_fonte(*p++);                                             // Desenho do caractere
            for(k = 0; k < 5; k++) {                                            // 5 colunas da fonte
                v = dobrar(FONTE_5X7[i + k], metade);                           // Altura dobrada
                I2C1_Wr(v);                                                     // Largura dobrada:
                I2C1_Wr(v);                                                     // a coluna vai duas vezes
            }
            I2C1_Wr(0x00);                                                      // Duas colunas
            I2C1_Wr(0x00);                                                      // de espaço
        }
        I2C1_Stop();                                                            // Fim da passada
    }
}

// Barra horizontal na linha "linha" (1 a 8): moldura de 128 pixels cheia
// até "valor" (0 a 128)
void oled_barra(unsigned short linha, unsigned short valor) {
    unsigned short x;                                                           // Coluna

    posicionar(linha - 1, 0);                                                   // Começo da linha
    comecar(OLED_DADOS);                                                        // Seguem dados
    for(x = 0; x < OLED_LARGURA; x++) {                                         // 128 colunas
        if(x < valor || x == 0 || x == OLED_LARGURA - 1) {                      // Cheia ou ponta
            I2C1_Wr(0x7E);                                                      // Pixels 1 a 6 acesos
        } else {                                                                // Vazia
            I2C1_Wr(0x42);                                                      // Só as bordas (pixels 1 e 6)
        }
    }
    I2C1_Stop();                                                                // Fim da transação
}

// Contraste (brilho) de 0 a 255: baixar o brilho poupa o OLED de marcar
void oled_contraste(unsigned short valor) {
    comecar(OLED_COMANDOS);                                                     // Seguem comandos
    I2C1_Wr(0x81);                                                              // Ajuste de contraste
    I2C1_Wr(valor);                                                             // Novo valor
    I2C1_Stop();                                                                // Fim da transação
}

// Acende (1) ou apaga (0) a tela; apagada, a memória guarda a imagem
void oled_ligar(unsigned short liga) {
    if(liga) {                                                                  // Acender
        comando(0xAF);                                                          // Display ligado
    } else {                                                                    // Apagar
        comando(0xAE);                                                          // Display em repouso
    }
}

// Cores invertidas (1: fundo aceso, letra apagada) ou normais (0)
void oled_inverter(unsigned short inverte) {
    if(inverte) {                                                               // Invertidas
        comando(0xA7);                                                          // Pixel em 0 aceso
    } else {                                                                    // Normais
        comando(0xA6);                                                          // Pixel em 1 aceso
    }
}
