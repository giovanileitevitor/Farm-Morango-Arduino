# Morango Farm — Firmware ESP32

Firmware para monitorar temperatura e umidade com um sensor DHT11, exibir os dados em um display TFT e disponibilizá-los por uma página web local. As leituras também são enviadas ao Supabase.

## Hardware e dispositivos

- **Controlador:** placa ESP32 Dev Module (`esp32dev`, framework Arduino).
- **Display:** TFT SPI retrato de 240 × 320 pixels, controlador ST7789 (GMT024-10).
- **Sensor:** DHT11 para temperatura e umidade.
- **Indicador de conexão:** LED azul no D2/GPIO 2; pisca a cada 500 ms enquanto o ESP32 está conectado ao Wi-Fi e fica apagado quando desconectado.
- **Rede:** Wi-Fi em modo estação; SSID e senha vêm de `src/secrets.h`.
- **Backend:** tabela `TB_FARM` no Supabase.

O ventilador, a bomba d'água e o aquecedor são comandados por módulos relé nos GPIOs 19, 25 e 26, respectivamente. Todas as saídas começam em LOW. O comando `FAN: ON` inicia ou reinicia o ciclo temporizado da FAN; `FAN: OFF` cancela o ciclo. `WATER: ON/OFF` controla a bomba e `HEATER: ON/OFF` controla o aquecedor. As saídas consideram módulos acionados em nível HIGH. Os GPIOs são ligados às entradas de sinal dos módulos relé, não diretamente às cargas.

## Pinagem

| ESP32 | Dispositivo / pino | Direção e função |
|---|---|---|
| GPIO 2 (D2) | LED azul de status | Saída digital. Pisca a cada 500 ms enquanto o Wi-Fi está conectado e fica LOW/apagado quando desconectado. |
| GPIO 4 | DHT11 DATA | Entrada/saída de dados usada pela biblioteca DHT. |
| GPIO 19 | IN do módulo relé do ventilador | Saída digital; LOW na inicialização e no estado OFF, HIGH no estado ON. |
| GPIO 25 | IN do módulo relé da bomba d'água | Saída digital; LOW na inicialização e no estado OFF, HIGH no estado ON. |
| GPIO 26 | IN do módulo relé do aquecedor | Saída digital; LOW na inicialização e no estado OFF, HIGH no estado ON. |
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

O `SPI.begin()` configura `SCK=GPIO 18`, `MOSI=GPIO 23`, `MISO=-1` e `CS=GPIO 5`. O objeto do display recebe `CS=5`, `DC=21` e `RST=22`. A inicialização usa `Adafruit_ST7789`, resolução 240 × 320 e rotação 0.

## Telas

### Splash de inicialização

Exibida durante cinco segundos. Mostra o título **Morango Farm**, a versão **V 1.0.0** e o inventor **Giovani L Vitor**. A animação desenha o crescimento em etapas: semente, planta e morango.

### Prévia da tela principal do TFT

![Prévia da tela principal no display TFT](eletronica/tela_display_tft.svg)

Prévia ilustrativa baseada no layout atual do firmware; os valores de sensor, rede e mensagem são exemplos.

### Tela principal no TFT

É a tela de operação contínua, em fundo grafite escuro com textos brancos e ícones verde claro. Exibe:

- título Morango Farm com um ícone de morango;
- indicador do estado do envio ao Supabase no canto superior direito;
- temperatura com ícone de termômetro;
- umidade com ícone de gota;
- umidade do solo com ícone de resistor (exibe `-- %` até um sensor ser integrado);
- ventilador, bomba d'água e aquecedor, com estados `ON`/`OFF`;
- ícone de Wi-Fi, SSID e IP na mesma linha;
- caixa de borda branca com somente a mensagem recebida pelo formulário HTTP.

O sensor de umidade do solo ainda é apenas um indicador visual: não há pino de entrada atribuído. O aquecedor é acionado pelo relé no GPIO 26 e inicia em `OFF`.

Os ícones de temperatura e umidade ficam vermelhos e azuis quando há leitura válida do DHT11 e cinza quando o sinal falta; a resistência do solo fica cinza até um sensor ser conectado e então usa laranja. O ícone de rede usa verde, o morango é vermelho e o texto é branco. A antiga barra gradiente não é desenhada.

### Página web local

A página servida pelo próprio ESP32 apresenta os valores dos sensores, o status dos três atuadores e três botões para ligar/desligar as saídas da FAN, da bomba e do aquecedor. Também inclui o formulário de mensagem para o display. O navegador atualiza as medidas e os estados a cada dois segundos.

![Prévia da página do servidor web Morango Farm](eletronica/tela_servidor_web.svg)

Prévia ilustrativa baseada no HTML/CSS atual do servidor; os valores exibidos são exemplos.

## APIs e serviços

### Servidor HTTP local do ESP32

O servidor usa a porta **80** e fica disponível no endereço IP local mostrado no display. Rotas implementadas em `src/network/WebPortal.cpp`:

| Método e rota | Uso |
|---|---|
| `GET /` | Página web de monitoramento e formulário de envio de mensagem. |
| `POST /enviar` | Recebe o campo de formulário `texto`, remove espaços nas extremidades, limita o conteúdo a 100 caracteres, remove acentos para exibição no TFT e atualiza `Mensagem Web`. Também reconhece os comandos de atuador abaixo. Após o envio, redireciona para `/`. |
| `POST /controle` | Recebe `device` (`FAN`, `WATER` ou `HEATER`) e `state` (`ON` ou `OFF`) dos botões de teste e encaminha o comando validado ao firmware. |
| `GET /dados` | API JSON usada pela página para obter dados do sensor e estados dos atuadores. Responde com `t` (temperatura), `u` (umidade), `soil` (umidade do solo), `s` (estado do DHT11) e os booleanos `fan`, `water` e `heater`. `soil` permanece `null` enquanto não houver sensor de solo integrado. |

Estados do sensor em `/dados`: `0` = aguardando leitura, `1` = leitura normal, `2` = falha persistente.

Comandos reconhecidos no campo **Enviar texto para o display** (sem distinção entre maiúsculas e minúsculas):

| Texto enviado | Ação |
|---|---|
| `FAN: ON` | Inicia/reinicia o ciclo repetitivo do ventilador: GPIO 19 fica HIGH por 30 segundos e LOW por 30 segundos; atualiza `wind_on`. |
| `FAN: OFF` | Interrompe o ciclo, desliga o ventilador e coloca GPIO 19 em LOW (`wind_on`). |
| `WATER: ON` | Liga o relé da bomba em GPIO 25 (HIGH) e atualiza `water_on`. |
| `WATER: OFF` | Desliga o relé da bomba em GPIO 25 (LOW) e atualiza `water_on`. |
| `HEATER: ON` | Liga o relé do aquecedor em GPIO 26 (HIGH). |
| `HEATER: OFF` | Desliga o relé do aquecedor em GPIO 26 (LOW). |

Quando o estado da FAN ou da bomba muda, o firmware agenda um envio imediato ao Supabase, assim que houver leitura do sensor e conexão Wi-Fi. O status dos três atuadores também aparece na página web e no display; os comandos aparecem em **Mensagem Web** no TFT.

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
7. Inicia o serviço ArduinoOTA quando o Wi-Fi conecta e o atende continuamente; encerra o serviço na desconexão e o reabre após reconectar.
8. Envia a leitura ao Supabase imediatamente quando os dados ficam disponíveis (ou após falha persistente) e a cada cinco minutos depois, enquanto houver conexão Wi-Fi.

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
| `eletronica/Diagrama_ESP32_DHT11_TFT.svg` | Diagrama das ligações do ESP32, DHT11 e TFT ST7789, incluindo os relés FAN (GPIO 19), bomba (GPIO 25) e aquecedor (GPIO 26). O sensor de solo segue previsto, sem pino definido. |
| `eletronica/` (demais imagens) | Diagramas de referência antigos com Arduino Uno; não representam a pinagem atual do firmware ESP32. |

### Diagrama de ligação atual

![Diagrama das ligações atuais e dos componentes previstos do projeto Morango Farm](eletronica/Diagrama_ESP32_DHT11_TFT.svg)

## Compilar e gravar

Projeto PlatformIO, ambiente `esp32dev`:

```sh
pio run
pio run --target upload
pio device monitor --baud 115200
```

Confira a porta serial selecionada pelo PlatformIO antes de gravar o firmware.

### Atualizar por OTA pelo VS Code

1. Edite `src/ota_secrets.h` e substitua `OTA_PASSWORD` por uma senha exclusiva. O arquivo local é ignorado pelo Git; `src/ota_secrets.h.example` serve de modelo.
2. Grave esta versão inicial por USB com o ambiente `esp32dev`.
3. No terminal integrado do VS Code, defina a variável com a mesma senha. No macOS/Linux:

```sh
export OTA_PASSWORD='sua-senha-OTA'
```

4. Se o VS Code já estava aberto, feche-o e abra-o pelo mesmo terminal para que a extensão PlatformIO receba a variável; ou execute a gravação diretamente no terminal.
5. Confirme que computador e ESP32 estão na mesma rede. O host configurado é `morango-farm.local`; se mDNS não resolver, altere `upload_port` em `platformio.ini` para o IP mostrado no display.
6. Selecione `esp32dev_ota` no PlatformIO e use **Upload**, ou execute:

```sh
pio run -e esp32dev_ota -t upload
```

O PlatformIO usa o protocolo `espota` na porta 3232 e autentica com `OTA_PASSWORD`. Mantenha a senha igual no arquivo local e na variável de ambiente. O ESP32 reinicia quando a gravação termina. A primeira gravação com suporte OTA precisa ser feita por USB.
