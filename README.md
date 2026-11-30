# Morango Farm — Firmware ESP32

Firmware para monitorar temperatura e umidade com um sensor DHT11, exibir os dados em um display TFT e disponibilizá-los por uma página web local. As leituras também são enviadas ao Supabase.

## Hardware e dispositivos

- **Controlador:** placa ESP32 Dev Module (`esp32dev`, framework Arduino).
- **Display:** TFT SPI quadrado de 240 × 240 pixels, controlador ST7789.
- **Sensor:** DHT11 para temperatura e umidade.
- **Indicador de conexão:** LED ligado ao GPIO 2 (normalmente o LED integrado à placa ESP32).
- **Rede:** Wi-Fi em modo estação; SSID e senha vêm de `src/secrets.h`.
- **Backend:** tabela `TB_FARM` no Supabase.

Não há bomba, válvula, relé ou ventilador configurado como saída neste firmware. Os campos `water_on` e `wind_on` são enviados como `false`.

## Pinagem

| ESP32 | Dispositivo / pino | Direção e função |
|---|---|---|
| GPIO 2 | LED de status | Saída digital. Fica HIGH quando o Wi-Fi está conectado e LOW quando desconectado. Também pisca se a inicialização do display falhar. |
| GPIO 4 | DHT11 DATA | Entrada/saída de dados usada pela biblioteca DHT. |
| GPIO 5 | TFT CS | Saída SPI de seleção do display (Chip Select). |
| GPIO 18 | TFT SCK / CLK | Saída de clock SPI. |
| GPIO 21 | TFT DC / A0 | Saída de seleção entre comando e dados do display. Não há I²C ativo usando esse pino. |
| GPIO 22 | TFT RST / RES | Saída de reset do controlador ST7789. |
| GPIO 23 | TFT MOSI / SDA | Saída SPI de dados do ESP32 para o display. No conector do TFT, o sinal pode estar marcado como `SDA`. |
| — | TFT MISO / SDO | Não conectado; o firmware só escreve no display. |
| 3V3 e GND | TFT e DHT11 | Alimentação e referência comum. Faça a ligação de alimentação conforme a especificação dos módulos e mantenha o terra comum ao ESP32. |
| Alimentação adequada | TFT LED / BL | Backlight. O firmware não controla brilho por GPIO; conecte conforme a placa do display. |

O DHT11 pode ser um módulo de 3 pinos (VCC, DATA, GND) ou o sensor sem placa. No sensor sem placa, confira o esquema do componente para a ligação do resistor de pull-up. O pino de dados usado no código é sempre GPIO 4.

### Barramento SPI do display

O `SPI.begin()` configura `SCK=GPIO 18`, `MOSI=GPIO 23`, `MISO=-1` e `CS=GPIO 5`. O objeto do display recebe `CS=5`, `DC=21` e `RST=22`. A inicialização usa `Adafruit_ST7789`, resolução 240 × 240 e rotação 0.

## Telas

### Splash de inicialização

Exibida durante cinco segundos. Mostra o título **Morango Farm**, a versão **V 1.0.0** e o inventor **Giovani L Vitor**. A animação desenha o crescimento em etapas: semente, planta e morango.

### Prévia da tela principal do TFT

![Prévia da tela principal no display TFT](eletronica/tela_display_tft.svg)

Prévia ilustrativa baseada no layout atual do firmware; os valores de sensor, rede e mensagem são exemplos.

### Tela principal no TFT

É a tela de operação contínua, em fundo branco. Exibe:

- título Morango Farm com um ícone de morango;
- indicador do estado do envio ao Supabase no canto superior direito;
- temperatura com ícone de termômetro;
- umidade com ícone de gota;
- ícone de Wi-Fi, SSID e IP na mesma linha;
- campo **Mensagem Web**, atualizado pelo formulário HTTP.

Os ícones de medição e rede usam verde; o morango é vermelho e o texto é azul. A antiga barra gradiente não é desenhada.

### Página web local

A página servida pelo próprio ESP32 apresenta os valores de temperatura e umidade, estado do sensor, formulário para enviar texto ao display e o texto atualmente exibido. O navegador atualiza as medidas a cada dois segundos.

![Prévia da página do servidor web Morango Farm](eletronica/tela_servidor_web.svg)

Prévia ilustrativa baseada no HTML/CSS atual do servidor; os valores exibidos são exemplos.

## APIs e serviços

### Servidor HTTP local do ESP32

O servidor usa a porta **80** e fica disponível no endereço IP local mostrado no display. Rotas implementadas em `src/network/WebPortal.cpp`:

| Método e rota | Uso |
|---|---|
| `GET /` | Página web de monitoramento e formulário de envio de mensagem. |
| `POST /enviar` | Recebe o campo de formulário `texto`, remove espaços nas extremidades, limita o conteúdo a 100 caracteres, remove acentos para exibição no TFT e atualiza `Mensagem Web`. Após o envio, redireciona para `/`. |
| `GET /dados` | API JSON usada pela página para obter dados do sensor. Responde com `t` (temperatura, uma casa decimal), `u` (umidade arredondada para inteiro) e `s` (estado). Valores `t` e `u` são `null` enquanto ainda não há leitura válida disponível. |

Estados do sensor em `/dados`: `0` = aguardando leitura, `1` = leitura normal, `2` = falha persistente.

### Supabase REST API

O firmware insere leituras na tabela **`TB_FARM`** através do endpoint REST `/rest/v1/TB_FARM` do projeto configurado em `src/secrets.h`. O envio é um `POST` JSON, feito por uma tarefa FreeRTOS separada para não bloquear o loop principal.

Campos enviados:

| Campo | Formato / valor |
|---|---|
| `device_id` | Texto fixo `farm_01`. |
| `temperature` | Temperatura em texto com uma casa decimal. |
| `umidade` | Umidade em texto com uma casa decimal. |
| `water_on` | Booleano; atualmente `false`. |
| `wind_on` | Booleano; atualmente `false`. |

O primeiro envio ocorre quando o sensor já forneceu dados ou atingiu falha persistente, desde que o Wi-Fi esteja conectado. Os próximos envios ocorrem a cada cinco minutos. A fila guarda no máximo a leitura mais recente. O status HTTP é usado pelo ícone no display: respostas 2xx indicam sucesso; outras respostas HTTP indicam erro. No código atual, o ícone também fica verde nos estados inicial e pendente (`0` e `-3`).

## Funcionamento do firmware

1. Inicializa a serial em 115200 baud, o LED e o display ST7789.
2. Inicializa o DHT11 e inicia a conexão Wi-Fi sem bloquear a sequência de inicialização.
3. Exibe a splash por cinco segundos e então mostra a tela principal.
4. Lê o DHT11 a cada dois segundos e calcula uma média móvel de até três amostras válidas.
5. Após três leituras inválidas consecutivas, marca o sensor como falho e descarta o buffer da média. A tela pode exibir a última leitura válida; para o envio à API, o código usa os valores padrão de temperatura `0.0` e umidade `10.0`.
6. Atende requisições HTTP, atualiza os dados da página e tenta reconectar ao Wi-Fi quando necessário.
7. Envia a leitura ao Supabase imediatamente quando os dados ficam disponíveis (ou após falha persistente) e a cada cinco minutos depois, enquanto houver conexão Wi-Fi.

## Configuração local e credenciais

Edite `src/secrets.h` localmente para configurar `WIFI_SSID`, `WIFI_PASS`, `SUPABASE_URL` e `SUPABASE_KEY`. Os valores de credenciais não são reproduzidos neste README. Não publique nem compartilhe a chave do Supabase junto ao código-fonte.

O cliente HTTPS usa `WiFiClientSecure::setInsecure()`, portanto não valida o certificado TLS do servidor. Essa configuração está marcada no código como apropriada apenas para testes; para uma instalação de produção, configure a CA do servidor.

## Estrutura do código

| Caminho | Responsabilidade |
|---|---|
| `src/main.cpp` | Inicialização e coordenação do loop principal. |
| `src/config.h` | Pinos, resolução, intervalos e valores padrão. |
| `src/secrets.h` | Credenciais locais de Wi-Fi e Supabase. |
| `src/display/DisplayManager.*` | Inicialização do ST7789, splash e tela principal. |
| `src/sensor/SensorManager.*` | Leitura, média móvel e detecção de falhas do DHT11. |
| `src/network/WifiManager.*` | Conexão, reconexão Wi-Fi e LED de status. |
| `src/network/WebPortal.*` | Página HTML e APIs HTTP locais. |
| `src/network/SupabaseClient.*` | Envio HTTPS/REST ao Supabase em uma tarefa FreeRTOS. |
| `src/app/TextUtils.*` | Remoção de acentos e escape HTML. |
| `src/app/StandbyManager.*` | Utilitário antigo de standby; não é instanciado pelo `main.cpp` atual. |
| `eletronica/Diagrama_ESP32_DHT11_TFT.svg` | Diagrama consolidado das ligações do ESP32, DHT11 e TFT ST7789. |
| `eletronica/` (demais imagens) | Diagramas de referência antigos com Arduino Uno; não representam a pinagem atual do firmware ESP32. |

### Diagrama de ligação atual

![Diagrama de ligação do ESP32 com DHT11 e TFT ST7789](eletronica/Diagrama_ESP32_DHT11_TFT.svg)

## Compilar e gravar

Projeto PlatformIO, ambiente `esp32dev`:

```sh
pio run
pio run --target upload
pio device monitor --baud 115200
```

Confira a porta serial selecionada pelo PlatformIO antes de gravar o firmware.
