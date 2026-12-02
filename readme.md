# Display OLED SSD1306 I2C com PIC18F25K50

Este projeto mostra como usar o display OLED de 0,96" (128x64 pixels, controlador SSD1306) com o microcontrolador PIC18F25K50 pelo barramento I2C. A biblioteca escreve o texto direto na memória do display, sem guardar a tela no PIC: o exemplo inteiro usa só 138 bytes de RAM.

![Amostra do Circuito](img/circuit.png)

## 🚀 Características

- Comunicação I2C a 400 kHz (modo rápido do SSD1306)
- Display detectado pelo ACK do I2C
- Texto com fonte 5x7: 8 linhas de 21 caracteres
- Letra grande (2x, 12 x 16 pixels): 4 linhas de 10 caracteres
- Barra horizontal de 0 a 128 pixels
- Símbolo de grau (`°`) na fonte, para temperaturas
- Ajuste de contraste, tela apagada/acesa e cores invertidas
- Sem buffer de tela: cabe em PICs com pouca RAM (um buffer de 128x64 gastaria 1.024 bytes)

## 📋 Pré-requisitos

### Software
- mikroC PRO for PIC v7.6.0 (edição, compilação e depuração)
- Proteus 9.0 (para simulação)

### Hardware Necessário
- PIC18F25K50 com cristal de 16 MHz (48 MHz com PLL 3x)
- Módulo OLED 0,96" I2C com SSD1306 (4 pinos: GND, VCC, SCL, SDA)
- Fonte de alimentação 5V
- Resistores pull-up para I2C (4.7kΩ), se o módulo não tiver

## 🔧 Conexões

### Pinagem do PIC18F25K50:
- RB0 (SDA) -> SDA do OLED
- RB1 (SCL) -> SCL do OLED
- VDD -> 5V
- VSS -> GND

### Módulo OLED I2C:
- GND -> GND
- VCC -> 5V (o módulo tem regulador de 3,3 V; aceita de 3,3 a 5 V)
- SCL -> SCL do PIC (RB1)
- SDA -> SDA do PIC (RB0)
- Endereço I2C: 0x3C (0x78 na escrita); alguns módulos passam para 0x3D (0x7A) trocando o resistor do verso

> ⚠️ A ordem dos pinos do módulo é **GND, VCC, SCL, SDA**. Há lotes com **VCC e GND trocados**: confira a serigrafia antes de ligar. O padrão I2C das placas Arcade (1 GND · 2 +5V · 3 SDA · 4 SCL) tem SDA e SCL na ordem inversa da do módulo.

## 📁 Estrutura do Projeto

```
OLED-SSD1306-With-PIC18F25K50/
├── src/
│   ├── main.c
│   ├── OLED_SSD1306_With_PIC18F25K50.hex
│   ├── OLED_SSD1306_With_PIC18F25K50.cfg
│   ├── OLED_SSD1306_With_PIC18F25K50.mcppi
│   └── bibis/
│       ├── oled_ssd1306.c
│       └── oled_ssd1306.h
├── img/
│   └── circuit.png
├── simulation/
│   └── OLED_SSD1306_With_PIC18F25K50.pdsprj
├── doc/
│   ├── manual_mikroC-v101.pdf
│   ├── datasheet_ssd1306.pdf
│   └── datasheet_pic18f25k50.pdf
├── .gitignore
├── license.md
└── readme.md
```

## 🛠️ Compilação e Simulação

1. Clone o repositório:
```bash
git clone https://github.com/genlicos/OLED-SSD1306-With-PIC18F25K50.git
```

2. Abra o arquivo `src/OLED_SSD1306_With_PIC18F25K50.mcppi` no mikroC PRO for PIC v7.6

3. Compile o projeto:
   - Faça as devidas modificações de sua preferência
   - Build o projeto (Ctrl+F9)
   - Firmware gerado `src/OLED_SSD1306_With_PIC18F25K50.hex`

4. Para simulação:
   - Abra o arquivo `simulation/OLED_SSD1306_With_PIC18F25K50.pdsprj` no Proteus
   - Execute a simulação (o display é o modelo `OLED12864I2C` do Proteus, com SSD1306)
   - O modelo do Proteus ignora a primeira transação I2C depois do `I2C1_Init`: por isso `oled_iniciar()` manda um comando de display desligado (0xAE) antes da configuração. No módulo real esse comando não muda nada

## 📄 Configuração Inicial

O código já vem com uma configuração inicial que pode ser modificada alterando os valores no arquivo `src/main.c`:

```c
// Configura pinos, I2C e o display
void inicializar_sistema() {
    // Inicializa comunicação I2C
    I2C1_Init(400000);
    delay_ms(100);

    // Inicializa o display
    if(!oled_iniciar()) {
        while(1);
    }
}
```

Funções da biblioteca (`src/bibis/oled_ssd1306.h`):

| Função | O que faz |
|---|---|
| `oled_iniciar()` | Configura o display e apaga a tela; devolve 1 se ele respondeu |
| `oled_limpar()` | Apaga a tela inteira |
| `oled_texto(linha, coluna, texto)` | Texto 5x7; linha de 1 a 8, coluna de 1 a 21 |
| `oled_texto_grande(linha, coluna, texto)` | Texto 2x nas linhas `linha` e `linha + 1` (1 a 7); coluna grande de 1 a 10 |
| `oled_barra(linha, valor)` | Barra com moldura, cheia até `valor` (0 a 128 pixels) |
| `oled_contraste(valor)` | Brilho de 0 a 255 |
| `oled_ligar(liga)` | 1 acende, 0 apaga (a imagem fica guardada no display) |
| `oled_inverter(inverte)` | 1 = cores invertidas |

## ⚡ Características Técnicas

1. **Comunicação I2C**
   - Velocidade: 400kHz
   - Resistores pull-up: 4.7kΩ
   - Endereço do OLED: 0x78 (0x3C em 7 bits)
   - Cada transação começa com um byte de controle: 0x00 = seguem comandos, 0x40 = seguem dados

2. **Display OLED**
   - 128 x 64 pixels, monocromático (azul, branco ou amarelo/azul conforme o módulo)
   - Memória do SSD1306 em 8 páginas de 128 colunas; cada byte acende 8 pixels em pé
   - Endereçamento por página (página e coluna em 3 bytes de comando): o texto vai direto para a memória do display
   - Bomba de carga interna ligada (o módulo só recebe VCC)
   - Fonte ASCII (0x20 a 0x7E) mais o símbolo de grau; sem acentos

3. **Recursos do PIC (exemplo completo)**
   - ROM: 2.277 bytes · RAM: 138 bytes (biblioteca: 1.189 bytes, dos quais 480 são a fonte)

## 🌡️ Funcionamento

1. Na inicialização:
   - Configura os pinos como digitais e o I2C a 400 kHz
   - Envia a sequência de configuração ao SSD1306 e apaga a tela
   - Sem resposta do display (fio solto ou endereço errado), o programa para

2. Em operação:
   - Escreve os textos fixos uma vez (título, contagem e o símbolo de grau)
   - A cada 100 ms mostra a contagem em letra grande e a barra acompanha a contagem (0 a 127 pixels)

> 💡 OLED marca com imagem parada por muito tempo (como uma TV de plasma). Em uso contínuo, baixe o contraste com `oled_contraste()` ou apague a tela com `oled_ligar(0)` quando ninguém estiver olhando.

## 🤝 Contribuindo

1. Faça um Fork do projeto
2. Crie uma Branch para sua modificação (`git checkout -b feature/AmazingFeature`)
3. Commit suas mudanças (`git commit -m 'Add some AmazingFeature'`)
4. Push para a Branch (`git push origin feature/AmazingFeature`)
5. Abra um Pull Request

## 📝 Licença

Este projeto está sob a licença MIT - veja o arquivo [license.md](license.md) para detalhes

## ✒️ Autor

* **Elison Nogueira** - *Trabalho Inicial* - [genlicos](https://github.com/genlicos)

## 🎁 Expressões de gratidão

* Compartilhe este projeto 📢
* Me Convide para uma cerveja 🍺
* Um agradecimento publicamente 🤝
