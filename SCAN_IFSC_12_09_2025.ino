#include <Wire.h> // Inclui a biblioteca Wire.h, essencial para comunicação I2C (Inter-Integrated Circuit).
#include <LiquidCrystal_I2C.h> // Inclui a biblioteca LiquidCrystal_I2C.h, que permite controlar displays LCD.
#include <SPI.h> // Inclui a biblioteca SPI.h, que habilita a comunicação Serial Peripheral Interface, usada para o cartão SD.
#include <SD.h> // Inclui a biblioteca SD.h, que fornece funcionalidades para ler e escrever o cartão SD.
#include <OneWire.h> // Inclui a biblioteca OneWire.h, necessária para comunicação com dispositivos que usam o protocolo OneWire, como o sensor de temperatura DS18B20.
#include <DallasTemperature.h> // Inclui a biblioteca DallasTemperature.h, que simplifica a leitura de dados do sensor DS18B20.
#include <Preferences.h> // Inclui a biblioteca Preferences.h, que permite armazenar dados de forma persistente na memória flash do ESP32 (Non-Volatile Storage - NVS).
#include <WiFi.h> // Inclui a biblioteca WiFi.h, que fornece funcionalidades para conectar o ESP32 a uma rede Wi-Fi.
#include <time.h> // Inclui a biblioteca time.h, que fornece funções para manipulação de tempo e data.
// --- INÍCIO INTEGRAÇÃO GOOGLE SHEETS --- // Marca o início da seção de código dedicada à integração com o Google Sheets.
#include <HTTPClient.h> // Inclui a biblioteca HTTPClient.h, que permite enviar e receber dados de um Google Apps Script.
#include <ArduinoJson.h> // Inclui a biblioteca ArduinoJson.h, usada para comunicação com o Google Apps Script.
#include <vector> // Inclui a biblioteca <vector>, que fornece a classe `std::vector`.
// `std::vector` é um contêiner de sequência que armazena elementos de um tipo específico
                  // em uma ordem linear, permitindo redimensionamento dinâmico.
                  // É usado para passar
                  // múltiplos dados para a função `escreverEmLista`.
// URL do Google Apps Script Web App 
const char* googleScriptURL = "https://script.google.com/macros/s/AKfycbyriKh-rHMb274_ru7mHEv2KIuPM97dHpGmL6SvlkY7hNkWb6sTqd6lS_5a5Q1cwzMD/exec";
// Esta URL é o endpoint para onde as requisições HTTP serão enviadas para interagir com a planilha.
// Variável para armazenar o nome da aba do scan atual
String currentScanSheetName = "";
// Declara uma variável global do tipo `String` para armazenar o nome da aba
                                  // da planilha do Google Sheets onde os dados do scan atual serão salvos.
                                  // É inicializada como uma string vazia.

// Declarações das funções do Google Sheets
String seguirRedirecionamento(String url);
// Declaração da função `seguirRedirecionamento`.
                                           // Esta função é responsável por lidar com redirecionamentos HTTP,
                                           // garantindo que a requisição chegue ao destino final.
bool escreverEmLista(String identificacao, const std::vector<String>& dados); // Declaração da função `escreverEmLista`.
// Esta função envia uma lista de dados para o Google Sheets,
                                                                             // especificando uma identificação (nome da aba) e um vetor de strings.
                                                                             // Retorna `true` se o envio for bem-sucedido, `false` caso contrário.

bool escreverEmCelula(String identificacao, String celula, String dado);
// Declaração da função `escreverEmCelula`.
                                                                        // Esta função escreve um único dado em uma célula específica
                                                                        // de uma aba identificada no Google Sheets.
void montarCabecalho(String _boardID, const String& colunaInicial, const std::vector<String>& cabecalhos); // Declaração da função `montarCabecalho`.
// Esta função verifica e, se necessário, cria o cabeçalho
                                                                                           
                // em uma nova aba do Google Sheets, garantindo que as colunas
                                                                          
                                                                          // estejam corretamente nomeadas.
// --- FIM INTEGRAÇÃO GOOGLE SHEETS --- // 


// =====================================================================
// DEFINIÇÕES DE PINOS, ENDEREÇOS E OBJETOS GLOBAIS - MOVIDOS PARA O TOPO
// =====================================================================

// DS18B20.
#define ONE_WIRE_BUS 4 // Define o pino GPIO 4 do ESP32 como o pino do sensor de temperatura DS18B20.
// COOLER
#define COOLER_PIN 5 // Define o pino GPIO 5 como o pino de controle para o cooler (ventilador).
// Driver Motor de Passo
#define MOTOR_EN_PIN 2 // Define o pino GPIO 2 como o pino de habilitação (Enable) do driver do motor de passo.
#define MOTOR_STEP_PIN 16 // Define o pino GPIO 16 como o pino de passo (Step) do driver do motor de passo.
#define MOTOR_DIR_PIN 17 // Define o pino GPIO 17 como o pino de direção (Direction) do driver do motor de passo.
// Sensor RF
#define RF_SENSOR_PIN 34 // Define o pino GPIO 34 como o pino de entrada analógica para o sensor de RF (Radiofrequência).
// Buzzer
#define BUZZER_PIN 25  // Define o pino GPIO 25 como o pino de controle para o buzzer.
// Cartão SD
#define SD_MISO 19 // Define o pino GPIO 19 como o pino MISO (Master In, Slave Out) para a comunicação SPI com o cartão SD.
#define SD_MOSI 23 // Define o pino GPIO 23 como o pino MOSI (Master Out, Slave In) para a comunicação SPI com o cartão SD.
#define SD_SCK 18  // Define o pino GPIO 18 como o pino SCK (Serial Clock) para a comunicação SPI com o cartão SD.
#define SD_CS 15   // Define o pino GPIO 15 como o pino CS (Chip Select) para a comunicação SPI com o cartão SD.
// AS5600
#define AS5600_ADDR 0x36 // Define o endereço I2C do sensor de ângulo magnético AS5600.
#define AS5600_ANGLE_HIGH 0x0E // Define o endereço do registrador para o byte alto do ângulo bruto no AS5600.
#define AS5600_ANGLE_LOW 0x0F  // Define o endereço do registrador para o byte baixo do ângulo bruto no AS5600.
// WiFi fixo 
#define WIFI_SSID "IFSC-PESQUISA" // Define o SSID (nome da rede) da rede Wi-Fi à qual o ESP32 tentará se conectar.
#define WIFI_PASS "i5s4pes7"      // Define a senha da rede Wi-Fi.
// PCF8574 teclado
#define PCF_ADDR 0x20 // Define o endereço I2C do expansor de I/O PCF8574, usado para interfacear o teclado matricial.
#define ROW1 (1 << 7) // Define a máscara de bit para a Linha 1 do teclado, mapeada para o bit 7 do PCF8574.
#define ROW2 (1 << 6) // Define a máscara de bit para a Linha 2 do teclado, mapeada para o bit 6 do PCF8574.
#define ROW3 (1 << 5) // Define a máscara de bit para a Linha 3 do teclado, mapeada para o bit 5 do PCF8574.
#define ROW4 (1 << 4) // Define a máscara de bit para a Linha 4 do teclado, mapeada para o bit 4 do PCF8574.
#define COL1 (1 << 3) // Define a máscara de bit para a Coluna 1 do teclado, mapeada para o bit 3 do PCF8574.
#define COL2 (1 << 2) // Define a máscara de bit para a Coluna 2 do teclado, mapeada para o bit 2 do PCF8574.
#define COL3 (1 << 1) // Define a máscara de bit para a Coluna 3 do teclado, mapeada para o bit 1 do PCF8574.
#define COL4 (1 << 0) // Define a máscara de bit para a Coluna 4 do teclado, mapeada para o bit 0 do PCF8574.
// Objetos globais
LiquidCrystal_I2C lcd(0x27, 16, 2); // Cria um objeto `lcd` da classe `LiquidCrystal_I2C`(O endereço I2C do módulo LCD é 0x27).
OneWire oneWire(ONE_WIRE_BUS); // Cria um objeto `oneWire`, associando-o ao pino `ONE_WIRE_BUS` (GPIO 4).
DallasTemperature sensors(&oneWire);
// Cria um objeto `sensors`, usado para interagir com o sensor de temperatura DS18B20.
// =====================================================================
// FIM DAS DEFINIÇÕES E OBJETOS GLOBAIS MOVIDOS
// =====================================================================

const char keys[4][4] = { // Declara uma matriz bidimensional de caracteres que representa o layout do teclado matricial 4x4.
  {'1', '2', '3', 'A'}, 
  {'4', '5', '6', 'B'}, 
  {'7', '8', '9', 'C'}, 
  {'*', '0', '#', 'D'}  
};
unsigned long lastDebounceTime = 0; // Variável para armazenar o último momento em que uma tecla foi pressionada.
// Usada para implementar a funcionalidade de "debounce" (eliminação de ruído) do teclado.

const unsigned long debounceDelay = 50;
// Constante que define o tempo mínimo que deve passar
                                        // entre duas leituras válidas de tecla para evitar múltiplos registros de um único pressionamento.
char lastKeyPressed = '\0'; // Variável para armazenar a última tecla válida que foi pressionada.
// Usada para garantir que uma tecla seja registrada apenas uma vez por pressionamento.
// Variáveis para controle de temperatura
unsigned long ultimaVerificacaoTemp = 0;
// Armazena o `millis()` da última vez que a temperatura foi verificada.
const unsigned long intervaloVerificacaoTemp = 60000;
// Define o intervalo (60 segundos) entre as verificações de temperatura.
float temperaturaAtual = 0.0;
// Armazena o valor da temperatura atual lida pelo sensor.
const float TEMP_LIMITE_COOLER = 40.0;
// Define a temperatura limite (em graus Celsius) acima da qual o cooler deve ser ativado.
// Variáveis para controle de data 
int diaAtual = 11; // Variável para armazenar o dia atual.
// Inicializada com um valor padrão, mas será atualizada via NTP.
int mesAtual = 9;
// Variável para armazenar o mês atual. Inicializada com um valor padrão, mas será atualizada via NTP.
int anoAtual = 2025; // Variável para armazenar o ano atual.
// Inicializada com um valor padrão, mas será atualizada via NTP.
unsigned long ultimaAtualizacaoData = 0;
// Armazena o `millis()` da última vez que a data foi "simulada" (usada como fallback se NTP falhar).
const unsigned long INTERVALO_DIA_SIMULADO = 86400000; // Define o intervalo (24 horas) para a atualização
                                                       // da data simulada, caso a conexão NTP não esteja disponível.
// Variáveis GLOBAIS que armazenam as configurações do NVS
Preferences preferences;
// Objeto global da classe `Preferences`, usado para gerenciar o armazenamento persistente de configurações.
float anguloTotal = 180.0;
// Armazena o ângulo total que o motor deve percorrer durante um scan. Valor padrão: 180.0 graus.
float anguloPasso = 5.0; // Armazena o incremento de ângulo entre cada leitura durante um scan. Valor padrão: 5.0 graus.
int leiturasPA = 1; // Padrão de 1 leitura por ângulo.
// Armazena o número de leituras de RF a serem feitas em cada ângulo.
float zeroPonto = 0.0;
// Armazena o valor do ângulo lido pelo sensor AS5600 que corresponde ao "ponto zero" do sistema.
int scanNumeroAtual = 0; // Usado para nomear abas do Google Sheets e arquivos SD.
// Armazena o número sequencial do scan atual.
float rfFilterValue = 0.0;
// Armazena um valor de limiar para filtrar leituras do sensor RF.
bool buzzerMuted = false;
// Armazena o estado do buzzer (mutado ou ativado).

bool scanAtivo = false;
// Indica se um scan está atualmente em execução.
String nomeArquivo = ""; // Nome do arquivo SD.
// Armazena o nome do arquivo CSV onde os dados do scan serão salvos no cartão SD.
bool wifiConectado = false;
// Indica se o ESP32 está conectado à rede Wi-Fi.

// --- NOVO: Variáveis para o novo filtro de ângulo ---
float anguloFiltradoGlobal = -1.0; // Variável global para armazenar o estado do filtro. Inicia em -1 para sinalizar que não foi inicializado.


// Variável para controle de sentido único do scan 
bool scanSentidoHorario = true;
// Define o sentido de rotação do motor para o scan.


// Declarações de funções 
void mostrarMenuPrincipal();
// Declaração da função que exibe o menu principal no LCD.
void processarTeclaMenuPrincipal(char tecla);
// Declaração da função que processa a tecla pressionada no menu principal.
void iniciarScanSalvo();
// Declaração da função que inicia um scan com as configurações salvas.
void configurarScanPersonalizado();
// Declaração da função que permite ao usuário configurar um scan personalizado.
void finalizarScan();
// Declaração da função que executa as ações de finalização de um scan.
void executarScan();
// Declaração da função que gerencia a execução do scan passo a passo.
void definirPontoZero();
// Declaração da função que permite ao usuário definir o ponto zero do sensor de ângulo.
bool irParaPontoZero();
// Declaração da função que move o motor para o ponto zero definido.
bool moverMotorParaAnguloPreciso(float anguloAlvo, bool mostrarNoLCD);
// Declaração da função que move o motor para um ângulo alvo específico.
void moverMotorPasso(bool sentidoHorario, int velocidade);
// Declaração da função que move o motor um único passo em uma direção e velocidade.
void mostrarMenuConfiguracoes();
// Declaração da função que exibe o menu de configurações.
void processarTeclaMenuConfiguracoes(char tecla);
// Declaração da função que processa a tecla pressionada no menu de configurações.
void mostrarMenuMaisOpcoes();
// Declaração da função que exibe o menu de mais opções.
void processarTeclaMenuMaisOpcoes(char tecla);
// Declaração da função que processa a tecla pressionada no menu de mais opções.
void mostrarMenuDadosRF();
// Declaração da função que exibe o menu de dados RF.
void processarTeclaMenuDadosRF(char tecla);
// Declaração da função que processa a tecla pressionada no menu de dados RF.
void mostrarStatusRF();
// Declaração da função que exibe o status atual do sensor RF.
void definirFiltroRF();
// Declaração da função que permite ao usuário definir o valor do filtro RF.
void mostrarMenuContScan();
// Declaração da função que exibe o menu de contagem de scan.
void mostrarStatusTemperatura();
// Declaração da função que exibe o status da temperatura.
void mostrarStatusWifi();
// Declaração da função que exibe o status da conexão Wi-Fi.
void mostrarMenuBuzzer();
// Declaração a função que exibe o menu de controle do buzzer.
// Funções do Buzzer 
void playTone(int freq, int duration); // Declaração da função que gera um tom no buzzer com frequência e duração especificadas.
void playScanStartSound(); // Declaração da função que toca um som específico para o início do scan.
void playScanEndSound();
// Declaração da função que toca um som específico para o fim do scan.
void playSDErrorSound();
// Declaração da função que toca um som específico para erros no cartão SD.
void playAngleNotFoundSound();
// Declaração da função que toca um som específico quando um ângulo não é encontrado.
void playGenericErrorSound();
// Declaração da função que toca um som genérico para outros erros.
void playConfirmationSound();
// Declaração da função que toca um som para confirmar uma ação.
void playMuteToggleSound();
// Declaração da função que toca um som ao alternar o estado do buzzer (mutar/desmutar).
// ----- Estados do scan -----
enum EstadoScan { // Representa os diferentes estados durante a execução de um scan.
  POSICIONANDO,    // Estado em que o motor está se movendo para o ângulo alvo.
  ESTABILIZANDO,   // Estado em que o sistema espera o motor estabilizar no ângulo alvo.
  COLETANDO_DADOS, // Estado em que os dados (RF, temperatura) são coletados no ângulo atual.
  AVANCANDO        // Estado em que o sistema calcula o próximo ângulo e se prepara para avançar.
};
EstadoScan estadoAtual = POSICIONANDO; // Variável que armazena o estado atual do scan, inicializada como `POSICIONANDO`.
bool primeiraExecucao = true; // Indica se é a primeira vez que a função `executarScan` está sendo chamada.
float anguloDestino = 0.0; // Armazena o ângulo para o qual o motor deve se mover no estado `POSICIONANDO`.
unsigned long tempoInicioEstado = 0; // Armazena o `millis()` quando o estado atual começou.
static unsigned long lastDataCollectionTime = 0;
// Timer para coleta a cada segundo. 
static int leiturasColetadas = 0;
// Contador de leituras coletadas para o ângulo atual.


// --------- Funções para controle de data e nome de arquivo  ---------
void atualizarDataSimulada() { // Função para atualizar a data e hora, usando NTP se disponível, ou simulando se não disponível.
  time_t now; // Declara uma variável `time_t` para armazenar o tempo atual.
    struct tm timeinfo;
  // Declara uma estrutura `tm` para armazenar informações de data e hora.
    bool ntp_ok = getLocalTime(&timeinfo);
  // Tenta obter a hora local via NTP e armazena o resultado.
  if (ntp_ok) { // Se a obtenção da hora via NTP foi bem-sucedida:
        diaAtual = timeinfo.tm_mday;
  // Atualiza o dia atual com o dia do mês obtido via NTP.
        mesAtual = timeinfo.tm_mon + 1;
  // Atualiza o mês atual (tm_mon é 0-11, então adiciona 1).
        anoAtual = timeinfo.tm_year + 1900;
  // Atualiza o ano atual (tm_year é anos desde 1900, então adiciona 1900).
  // Salva a data atualizada via NTP no NVS para persistência.
        preferences.putInt("diaAtual", diaAtual);
        preferences.putInt("mesAtual", mesAtual);
        preferences.putInt("anoAtual", anoAtual);
  Serial.println("NVS: Data atualizada e salva via NTP: " + String(diaAtual) + "/" + String(mesAtual) + "/" + String(anoAtual)); // DEBUG.
  } else { // Se a obtenção da hora via NTP falhou:
        if (millis() - ultimaAtualizacaoData >= INTERVALO_DIA_SIMULADO) { // Verifica se o intervalo para simular um novo dia passou.
  diaAtual++; // Incrementa o dia.
            if (diaAtual > 30) { // Se o dia ultrapassar 30 (simulação de mês com 30 dias):
                diaAtual = 1;
  // Reseta o dia para 1.
                mesAtual++;
  // Incrementa o mês.
                if (mesAtual > 12) { // Se o mês ultrapassar 12:
                    mesAtual = 1;
  // Reseta o mês para 1.
                    anoAtual++;
  // Incrementa o ano.
                }
            }
            ultimaAtualizacaoData = millis();
  // Atualiza o `millis()` da última atualização de data simulada.
        }
    }
}

// Formato do nome do arquivo
String obterNomeArquivo() { // Função para gerar o nome do arquivo CSV para o cartão SD.
  char fileNameBuffer[60]; // Declara um buffer de caracteres para construir o nome do arquivo.
    time_t now;
  // Declara uma variável `time_t` para o tempo atual.
    struct tm timeinfo;
  // Declara uma estrutura `tm` para informações de data e hora.
  if (getLocalTime(&timeinfo)) { // Tenta obter a hora local via NTP.
  sprintf(fileNameBuffer, "/SCAN_%02d_%02d_%02d_%04d.csv", // Formata a string do nome do arquivo.
                scanNumeroAtual, // Insere o número do scan atual.
                timeinfo.tm_mday, // Insere o dia do mês.
                timeinfo.tm_mon + 1, // Insere o mês.
                timeinfo.tm_year + 1900);
  // Insere o ano.
    } else { // Se a obtenção da hora via NTP falhou:
        Serial.println("NTP time not available for filename. Using simulated date.");
  // Imprime uma mensagem de depuração.
        atualizarDataSimulada(); // Chama a função para atualizar a data simulada.
  // Formato para quando o NTP não está disponível, com indicação "_NO_TIME"
        sprintf(fileNameBuffer, "/SCAN_%02d_%02d_%02d_%04d_NO_TIME.csv", // Formata a string do nome do arquivo com "_NO_TIME".
                scanNumeroAtual, // Insere o número do scan atual.
                diaAtual, // Insere o ultimo dia salvo.
                mesAtual, // Insere o ultimo mês salvo.
   
               anoAtual); // Insere o ultimo ano salvo.
  }
    return String(fileNameBuffer); // Retorna o nome do arquivo como um objeto `String`.
}


// --- INÍCIO INTEGRAÇÃO GOOGLE SHEETS ---
String seguirRedirecionamento(String url) { // Função para seguir redirecionamentos HTTP.
  HTTPClient http;
  // Cria um objeto `HTTPClient`.
  http.begin(url); // Inicia a conexão HTTP com a URL fornecida.
  int httpCode = http.GET();
  // Envia uma requisição GET e armazena o código de resposta HTTP.
  Serial.println("Sheets: Seguindo redirecionamento. Codigo: " + String(httpCode));
  // Imprime o código de resposta para depuração.

  if (httpCode == HTTP_CODE_MOVED_PERMANENTLY || httpCode == HTTP_CODE_FOUND) { // Se o código de resposta indica um redirecionamento (301 ou 302):
    String newUrl = http.getLocation();
  // Obtém a nova URL para a qual a requisição foi redirecionada.
    http.end(); // Encerra a conexão HTTP atual.
  Serial.println("Sheets: Redirecionado para: " + newUrl); // Imprime a nova URL para depuração.
    return seguirRedirecionamento(newUrl);
  // Chama a função com a nova URL para seguir o redirecionamento.
  } else { // Se não houver redirecionamento:
    String response = http.getString();
  // Obtém o corpo da resposta HTTP.
    http.end(); // Encerra a conexão HTTP.
    return response; // Retorna a resposta.
  }
}

// Função escreverEmLista para aceitar std::vector<String>
bool escreverEmLista(String identificacao, const std::vector<String>& dados) { // Função para escrever uma lista de dados no Google Sheets.
  if (WiFi.status() != WL_CONNECTED) { // Verifica se o Wi-Fi está conectado.
  Serial.println("Sheets: WiFi não conectado. Não é possível enviar dados para o Sheets."); // Mensagem de erro se não conectado.
  return false; // Retorna falso indicando falha.
  }

  bool flag_envio = 0;
  // Flag para indicar o sucesso do envio, inicializada como falso.
  String url = googleScriptURL;
  // Usa a URL do Google Apps Script.
  HTTPClient http; // Cria um objeto `HTTPClient`.
  http.begin(url);
  // Inicia a conexão HTTP.
  http.addHeader("Content-Type", "application/json"); // Adiciona o cabeçalho Content-Type para indicar que o corpo da requisição é JSON.
  StaticJsonDocument<512> jsonDoc; // Cria um documento JSON estático com capacidade de 512 bytes.
  jsonDoc["action"] = "escreverEmLista";
  // Define a ação no JSON como "escreverEmLista".
  jsonDoc["identificacao"] = identificacao; // Define a identificação (nome da aba) no JSON.
  JsonArray jsonDados = jsonDoc.createNestedArray("dados"); // Cria um array JSON aninhado chamado "dados".
  for (const String& item : dados) { // Repete sobre cada item no vetor `dados`.
    jsonDados.add(item);
  // Adiciona o item ao array JSON.
  }

  String jsonString; // Declara uma String para armazenar o JSON.
  serializeJson(jsonDoc, jsonString); // Serializa o documento JSON para uma String.
  Serial.println("Sheets: Enviando para: " + url);
  // Imprime a URL de destino.
  Serial.println("Sheets: JSON a ser enviado: " + jsonString);
  // Imprime o JSON que será enviado.
  int httpResponseCode = http.POST(jsonString);
  // Envia a requisição POST com o JSON e obtém o código de resposta.
  Serial.println("Sheets: HTTP Response code: " + String(httpResponseCode)); // Imprime o código de resposta.
  if (httpResponseCode == HTTP_CODE_MOVED_PERMANENTLY || httpResponseCode == HTTP_CODE_FOUND) { // Se houver redirecionamento:
    String newUrl = http.getLocation();
  // Obtém a nova URL.
    http.end(); // Encerra a conexão.
    String finalResponse = seguirRedirecionamento(newUrl); // Segue o redirecionamento recursivamente.
  Serial.println("Sheets: Resposta final após redirecionamento: " + finalResponse); // Imprime a resposta final.
  if (finalResponse.indexOf("Dados salvos com sucesso") != -1) { // Verifica se a resposta final contém a mensagem de sucesso.
  Serial.println("Sheets: Dados enviados com sucesso para o Sheets (após redirecionamento)"); // Mensagem de sucesso.
        flag_envio = 1;
  // Define a flag de envio como sucesso.
    } else {
        Serial.println("Sheets: Erro ao enviar dados para o Sheets (após redirecionamento). Resposta: " + finalResponse);
  // Mensagem de erro.
        flag_envio = 0; // Define a flag de envio como falha.
  }

  } else if (httpResponseCode > 0) { // Se a requisição foi bem-sucedida (código > 0) e não houve redirecionamento:
    String response = http.getString();
  // Obtém o corpo da resposta.
    Serial.println("Sheets: Resposta do Sheets: " + response); // Imprime a resposta.
    http.end();
  // Encerra a conexão.
     if (response.indexOf("Dados salvos com sucesso") != -1) { // Verifica se a resposta contém a mensagem de sucesso.
  Serial.println("Sheets: Dados enviados com sucesso para o Sheets"); // Mensagem de sucesso.
        flag_envio = 1;
  // Define a flag de envio como sucesso.
    } else {
        Serial.println("Sheets: Erro ao enviar dados para o Sheets. Resposta: " + response);
  // Mensagem de erro.
        flag_envio = 0; // Define a flag de envio como falha.
  }
  } else { // Se houve um erro na requisição HTTP:
    Serial.println("Sheets: Erro na solicitação HTTP: " + String(httpResponseCode));
  // Mensagem de erro.
    http.end(); // Encerra a conexão.
    flag_envio = 0; // Define a flag de envio como falha.
  }
  return flag_envio; // Retorna o status do envio.
}

bool escreverEmCelula(String identificacao, String celula, String dado) { // Função para escrever um dado em uma célula específica do Google Sheets.
  if (WiFi.status() != WL_CONNECTED) { // Verifica se o Wi-Fi está conectado.
  Serial.println("Sheets: WiFi não conectado. Não é possível escrever em célula no Sheets."); // Mensagem de erro.
    return false;
  // Retorna falso.
  }
  bool flag_envio = 0; // Flag para indicar o sucesso do envio.
  String url = googleScriptURL; // Usa a URL do Google Apps Script.
  HTTPClient http; // Cria um objeto `HTTPClient`.
  http.begin(url);
  // Inicia a conexão HTTP.
  http.addHeader("Content-Type", "application/json"); // Adiciona o cabeçalho Content-Type.
  StaticJsonDocument<200> jsonDoc;
  // Cria um documento JSON estático com capacidade de 200 bytes.
  jsonDoc["action"] = "escreverEmCelula"; // Define a ação no JSON.
  jsonDoc["identificacao"] = identificacao; // Define a identificação (nome da aba).
  jsonDoc["celula"] = celula; // Define a célula de destino.
  jsonDoc["dado"] = dado; // Define o dado a ser escrito.
  String jsonString; // Declara uma String para o JSON serializado.
  serializeJson(jsonDoc, jsonString); // Serializa o documento JSON.
  Serial.println("Sheets: Enviando celula para: " + url); // Imprime a URL de destino.
  Serial.println("Sheets: JSON celula: " + jsonString); // Imprime o JSON que será enviado.
  int httpResponseCode = http.POST(jsonString);
  // Envia a requisição POST.
  Serial.println("Sheets: HTTP Response code celula: " + String(httpResponseCode)); // Imprime o código de resposta.
  if (httpResponseCode == HTTP_CODE_MOVED_PERMANENTLY || httpResponseCode == HTTP_CODE_FOUND) { // Se houver redirecionamento:
    String newUrl = http.getLocation();
  // Obtém a nova URL.
    http.end(); // Encerra a conexão.
    seguirRedirecionamento(newUrl); // Segue o redirecionamento.
  Serial.println("Sheets: Comando escreverEmCelula enviado (após redirecionamento)"); // Mensagem de sucesso.
    flag_envio = 1;
  // Define a flag de envio como sucesso.
  } else if (httpResponseCode > 0) { // Se a requisição foi bem-sucedida:
    String response = http.getString();
  // Obtém o corpo da resposta.
    Serial.println("Sheets: Resposta de escreverEmCelula: " + response); // Imprime a resposta.
    http.end();
  // Encerra a conexão.
    flag_envio = 1; // Define a flag de envio como sucesso.
  } else { // Se houve um erro:
    Serial.println("Sheets: Erro ao enviar comando escreverEmCelula: " + String(httpResponseCode));
  // Mensagem de erro.
    http.end(); // Encerra a conexão.
    flag_envio = 0; // Define a flag de envio como falha.
  }
  return flag_envio; // Retorna o status do envio.
}

String lerCelula(String identificacao, String celula) { // Função para ler o conteúdo de uma célula específica do Google Sheets.
  if (WiFi.status() != WL_CONNECTED) { // Verifica se o Wi-Fi está conectado.
  Serial.println("Sheets: WiFi não conectado. Não é possível ler célula no Sheets."); // Mensagem de erro.
    return "Erro: WiFi desconectado";
  // Retorna uma string de erro.
  }
  String url = googleScriptURL; // Usa a URL do Google Apps Script.
  HTTPClient http; // Cria um objeto `HTTPClient`.
  http.begin(url); // Inicia a conexão HTTP.
  http.addHeader("Content-Type", "application/json"); // Adiciona o cabeçalho Content-Type.
  StaticJsonDocument<200> jsonDoc; // Cria um documento JSON estático.
  jsonDoc["action"] = "lerCelula"; // Define a ação no JSON.
  jsonDoc["identificacao"] = identificacao;
  // Define a identificação (nome da aba).
  jsonDoc["celula"] = celula; // Define a célula a ser lida.
  String jsonString;
  // Declara uma String para o JSON serializado.
  serializeJson(jsonDoc, jsonString); // Serializa o documento JSON.
  Serial.println("Sheets: Enviando lerCelular para: " + url); // Imprime a URL de destino.
  Serial.println("Sheets: JSON lerCelula: " + jsonString);
  // Imprime o JSON que será enviado.

  int httpResponseCode = http.POST(jsonString); // Envia a requisição POST.
  Serial.println("Sheets: HTTP Response code lerCelula: " + String(httpResponseCode)); // Imprime o código de resposta.
  if (httpResponseCode == HTTP_CODE_MOVED_PERMANENTLY || httpResponseCode == HTTP_CODE_FOUND) { // Se houver redirecionamento:
    String newUrl = http.getLocation();
  // Obtém a nova URL.
    http.end(); // Encerra a conexão.
    return seguirRedirecionamento(newUrl);
  // Segue o redirecionamento e retorna a resposta final.
  } else if (httpResponseCode > 0) { // Se a requisição foi bem-sucedida:
    String response = http.getString();
  // Obtém o corpo da resposta.
    Serial.println("Sheets: Resposta de lerCelula: " + response); // Imprime a resposta.
    http.end();
  // Encerra a conexão.
    return response; // Retorna a resposta.
  } else { // Se houve um erro:
    Serial.println("Sheets: Erro ao ler célula: " + String(httpResponseCode));
  // Mensagem de erro.
    http.end(); // Encerra a conexão.
    return "Erro ao ler célula"; // Retorna uma string de erro.
  }
}

void montarCabecalho(String _boardID, const String& colunaInicial, const std::vector<String>& cabecalhos) { // Função para montar o cabeçalho em uma aba do Google Sheets.
  if (WiFi.status() != WL_CONNECTED) { // Verifica se o Wi-Fi está conectado.
  Serial.println("Sheets: WiFi não conectado. Não é possível montar cabeçalho no Sheets."); // Mensagem de erro.
    return; // Retorna.
  }
  String celulaVerificacao = colunaInicial + "1"; // Constrói a referência da célula para verificação (ex: "A1").
  String celula = lerCelula(_boardID, celulaVerificacao); // Tenta ler o conteúdo da célula de verificação.
  if (celula.indexOf(cabecalhos[0]) == -1 && celula.indexOf("Erro") == -1) { // Se o conteúdo da célula não contém o primeiro cabeçalho E não é uma mensagem de erro:
    Serial.println("Sheets: Cabeçalho não encontrado ou incompleto para aba " + _boardID + ". Montando...");
  // Mensagem de depuração.
    char coluna = colunaInicial[0]; // Obtém o caractere da coluna inicial (ex: 'A').
  for (size_t i = 0; i < cabecalhos.size(); i++) { // Repete sobre cada cabeçalho no vetor `cabecalhos`.
  String celulaAlvo = String(coluna) + "1"; // Constrói a referência da célula alvo (ex: "A1", "B1", etc.).
  int tentativas = 0; // Contador de tentativas para escrever na célula.
  while (escreverEmCelula(_boardID, celulaAlvo, cabecalhos[i]) == 0 && tentativas < 5) { // Tenta escrever o cabeçalho na célula, com até 5 tentativas.
  delay(100); // Pequeno atraso entre as tentativas.
          tentativas++; // Incrementa o contador de tentativas.
  }
      if (tentativas == 5) { // Se todas as tentativas falharam:
          Serial.println("Sheets: Falha crítica ao escrever cabeçalho na célula " + celulaAlvo + ".");
  // Mensagem de erro crítico.
      }
      coluna++;
  // Avança para a próxima coluna (ex: 'A' para 'B').
    }
     Serial.println("Sheets: Cabeçalho escrito.");
  // Mensagem de sucesso.
  } else {
     Serial.println("Sheets: Cabeçalho já existe ou erro na leitura da célula: " + celula + ".");
  // Mensagem se o cabeçalho já existe ou houve erro na leitura.
  }
}

// --- FIM INTEGRAÇÃO GOOGLE SHEETS --- 

// --- Funções do Buzzer ---
void playTone(int freq, int duration) { // Função para tocar um tom no buzzer.
  if (!buzzerMuted) { // Verifica se o buzzer não está mutado.
        tone(BUZZER_PIN, freq, duration);
  // Gera um tom no `BUZZER_PIN` com a frequência e duração especificadas.
        delay(duration); // Espera pela duração do tom.
        noTone(BUZZER_PIN);
  // Para de gerar o tom.
    }
}
// Duração dos tons
void playScanStartSound() { playTone(1000, 600); delay(300); playTone(1200, 600);
} // Toca uma sequência de tons para indicar o início do scan.
void playScanEndSound() { playTone(1200, 600); delay(300);
 playTone(1000, 600); }   // Toca uma sequência de tons para indicar o fim do scan.
 void playSDErrorSound() { playTone(500, 900); delay(300); playTone(400, 900); }     // Toca uma sequência de tons para indicar um erro no SD.
 void playAngleNotFoundSound() { playTone(700, 600); delay(300); playTone(600, 600); delay(300); playTone(500, 600);
} // Toca uma sequência de tons para indicar que um ângulo não foi encontrado.
void playGenericErrorSound() { playTone(300, 1200);
}                               // Toca um tom longo para indicar um erro genérico.
 void playConfirmationSound() { playTone(1500, 480); }                              // Toca um tom para confirmar uma ação.
 void playMuteToggleSound() { playTone(800, 300); delay(180); playTone(900, 300); } // Toca uma sequência de tons ao alternar o estado do buzzer.
// --- Fim Funções do Buzzer ---


// ----------------- Verificar Temperatura -----------------
void verificarTemperatura() { // Função para verificar a temperatura e controlar o cooler.
  sensors.requestTemperatures(); // Solicita a leitura de temperatura do sensor.
temperaturaAtual = sensors.getTempCByIndex(0); // Obtém a temperatura do sensor em Celsius.
  digitalWrite(COOLER_PIN, temperaturaAtual > TEMP_LIMITE_COOLER ? LOW : HIGH); // Controla o cooler:
                                                                            // Se `temperaturaAtual` for maior que `TEMP_LIMITE_COOLER`,
       
                                                                                // o `COOLER_PIN` é definido como LOW (ligado, assumindo lógica inversa).
  // Caso contrário, é definido como HIGH (desligado).
ultimaVerificacaoTemp = millis(); // Atualiza o `millis()` da última verificação de temperatura.
}

// ----------------- Teclado -----------------
void writePCF(uint8_t data) { // Função para escrever um byte de dados no PCF8574 (usado para controlar as linhas do teclado).
  Wire.beginTransmission(PCF_ADDR); // Inicia a transmissão I2C para o endereço do PCF8574.
Wire.write(data); // Escreve o byte de dados no PCF8574.
  Wire.endTransmission(); // Finaliza a transmissão I2C.
}

uint8_t readPCF() { // Função para ler um byte de dados do PCF8574 (usado para ler as colunas do teclado).
  Wire.requestFrom(PCF_ADDR, 1); // Solicita 1 byte de dados do PCF8574.
return Wire.available() ? Wire.read() : 0xFF;
  // Se há dados disponíveis, lê o byte; caso contrário, retorna 0xFF.
}

char getKey() { // Função para ler uma tecla pressionada do teclado matricial com debounce.
char key = '\0';
  // Inicializa a variável `key` como nula.
for (int row = 0; row < 4; row++) { // Repete sobre cada linha do teclado (0 a 3).
  uint8_t rowMask = 0xFF; // Inicializa a máscara de linha com todos os bits HIGH.
  switch (row) { // Define qual linha será ativada (LOW) para varredura.
case 0: rowMask &= ~ROW1; break;
  // Ativa a Linha 1.
case 1: rowMask &= ~ROW2; break; // Ativa a Linha 2.
case 2: rowMask &= ~ROW3; break;
  // Ativa a Linha 3.
case 3: rowMask &= ~ROW4; break; // Ativa a Linha 4.
}
writePCF(rowMask);
  // Escreve a máscara no PCF8574 para ativar a linha atual.
delayMicroseconds(100); // Pequeno atraso para estabilização.
  uint8_t cols = readPCF() & 0x0F; // Lê o estado das colunas do PCF8574 e isola os 4 bits menos significativos (colunas).
  for (int col = 0; col < 4; col++) { // Repete sobre cada coluna (0 a 3).
  if (!(cols & (1 << (3 - col)))) { // Verifica se a coluna atual está LOW (indicando que uma tecla foi pressionada).
  key = keys[row][col]; // Atribui a tecla correspondente da matriz `keys`.
    break;
  // Sai do loop de colunas, pois uma tecla foi encontrada.
  }
}
writePCF(0xFF);
  // Desativa todas as linhas (escreve 0xFF) para evitar leituras fantasmas.
if (key != '\0') break;
  // Se uma tecla foi encontrada, sai do loop de linhas.
}
if (key != '\0' && key != lastKeyPressed && (millis() - lastDebounceTime > debounceDelay)) { // Aplica o debounce:
                                                                                  
             // Se uma tecla foi encontrada,
                                                                                    
           // é diferente da última tecla pressionada,
                                                                                     
          // E o tempo de debounce passou:
lastDebounceTime = millis();
  // Atualiza o tempo do último debounce.
lastKeyPressed = key; // Armazena a tecla como a última tecla válida.
  return key; // Retorna a tecla.
}
if (key == '\0') lastKeyPressed = '\0';
  // Se nenhuma tecla está sendo pressionada, reseta `lastKeyPressed`.
return '\0'; // Retorna nulo se nenhuma tecla válida foi detectada.
}

char getRawKey() { // Função para ler uma tecla pressionada do teclado matricial sem debounce (leitura "crua").
  char key = '\0'; // Inicializa a variável `key` como nula.
  for (int row = 0; row < 4; row++) { // Repete sobre cada linha do teclado.
  uint8_t rowMask = 0xFF; // Inicializa a máscara de linha.
switch (row) { // Ativa a linha atual.
  case 0: rowMask &= ~ROW1; break;
case 1: rowMask &= ~ROW2; break;
case 2: rowMask &= ~ROW3; break;
  case 3: rowMask &= ~ROW4; break;
}
writePCF(rowMask); // Escreve a máscara no PCF8574.
delayMicroseconds(100); // Pequeno atraso.
  uint8_t cols = readPCF() & 0x0F; // Lê o estado das colunas.
  for (int col = 0; col < 4; col++) { // Repete sobre cada coluna.
  if (!(cols & (1 << (3 - col)))) { // Verifica se a coluna está LOW.
    key = keys[row][col];
  // Atribui a tecla.
    break; // Sai do loop de colunas.
  }
}
writePCF(0xFF); // Desativa todas as linhas.
  if (key != '\0') break; // Se uma tecla foi encontrada, sai do loop de linhas.
}
return key;
  // Retorna a tecla.
}

bool checkPCF() { // Função para verificar a comunicação com o PCF8574.
Wire.beginTransmission(PCF_ADDR);
  // Inicia a transmissão I2C para o endereço do PCF8574.
  if (Wire.endTransmission() != 0) { // Se `endTransmission()` retorna um valor diferente de 0, indica um erro.
    playGenericErrorSound();
  // Toca um som de erro genérico.
    return false; // Retorna falso indicando falha na comunicação.
}
return true;
  // Retorna verdadeiro indicando sucesso na comunicação.
}

// ----------------- AS5600 -----------------
uint8_t as5600Read(uint8_t reg) { // Função para ler um byte de um registrador específico do sensor AS5600.
  Wire.beginTransmission(AS5600_ADDR); // Inicia a transmissão I2C para o endereço do AS5600.
Wire.write(reg);
  // Escreve o endereço do registrador que se deseja ler.
Wire.endTransmission(false);
  // Finaliza a transmissão, mas mantém a conexão ativa (repeated start).
Wire.requestFrom(AS5600_ADDR, 1);
  // Solicita 1 byte de dados do AS5600.
return Wire.available() ? Wire.read() : 0;
  // Se há dados disponíveis, lê o byte; caso contrário, retorna 0.
}

bool as5600Begin() { // Função para verificar a comunicação inicial com o sensor AS5600.
  Wire.beginTransmission(AS5600_ADDR); // Inicia a transmissão I2C para o endereço do AS5600.
  if (Wire.endTransmission() != 0) { // Se `endTransmission()` retorna um valor diferente de 0, indica um erro.
    playGenericErrorSound();
  // Toca um som de erro genérico.
    return false; // Retorna falso indicando falha na comunicação.
}
return true;
  // Retorna verdadeiro indicando sucesso na comunicação.
}

float as5600GetAngle() { // Função para obter o ângulo bruto do sensor AS5600.
  uint8_t highByte = as5600Read(AS5600_ANGLE_HIGH); // Lê o byte alto do registrador de ângulo.
uint8_t lowByte = as5600Read(AS5600_ANGLE_LOW);
  // Lê o byte baixo do registrador de ângulo.
uint16_t rawAngle = (highByte << 8) | lowByte;
  // Combina os dois bytes para formar o ângulo bruto de 12 bits.
return (rawAngle * 360.0) / 4096.0;
  // Converte o valor bruto (0-4095) para um ângulo em graus (0-360).
}

// --- FUNÇÃO DE FILTRO TOTALMENTE NOVA E CORRIGIDA ---
float getAnguloFiltrado() {
    float anguloBruto = as5600GetAngle(); // Pega a leitura absoluta e "crua" do sensor

    // Na primeira vez que a função roda, apenas inicializa o filtro com o valor atual
    if (anguloFiltradoGlobal < 0) {
        anguloFiltradoGlobal = anguloBruto;
    }

    // Calcula a menor diferença entre o último ângulo filtrado e o novo ângulo bruto.
    // Isso resolve o problema do salto de 359 para 0 graus.
    float diff = anguloBruto - anguloFiltradoGlobal;
    if (diff > 180.0) {
        diff -= 360.0;
    } else if (diff < -180.0) {
        diff += 360.0;
    }

    // Adiciona uma pequena fração da diferença ao ângulo filtrado para suavizá-lo.
    // Um fator menor significa mais suavização (movimento mais lento do valor).
    float fatorSuavizacao = 0.1; 
    anguloFiltradoGlobal += fatorSuavizacao * diff;

    // Garante que o valor final permaneça no intervalo de 0 a 360.
    if (anguloFiltradoGlobal >= 360.0) {
        anguloFiltradoGlobal -= 360.0;
    } else if (anguloFiltradoGlobal < 0) {
        anguloFiltradoGlobal += 360.0;
    }

    return anguloFiltradoGlobal;
}


float converterParaAnguloRelativo(float anguloAbsoluto) { // Função para converter um ângulo absoluto para um ângulo relativo ao ponto zero.
  float relativo = anguloAbsoluto - zeroPonto; // Calcula a diferença entre o ângulo absoluto e o ponto zero.
  if (relativo < 0) relativo += 360.0; // Se o ângulo relativo for negativo, adiciona 360 para mantê-lo no intervalo 0-360.
  if (relativo >= 360.0) relativo -= 360.0; // Se o ângulo relativo for 360 ou mais, subtrai 360 para mantê-lo no intervalo 0-360.
  return relativo; // Retorna o ângulo relativo.
}

// --------- Entrada LCD com backspace (Versão do Menu-ok.txt, mais flexível) ---------
String entradaDadosLCD(String titulo, bool decimal, bool inteiro = false) { // Função para obter entrada de dados do usuário via teclado e exibir no LCD.
  String entrada = ""; // Inicializa a string de entrada vazia.
  while (true) { // Loop infinito até que o usuário confirme ou cancele a entrada.
lcd.clear();
  // Limpa o display LCD.
lcd.print(titulo); // Exibe o título da entrada (ex: "Angulo Total:").
lcd.setCursor(0, 1);
  // Move o cursor para a segunda linha do LCD.
lcd.print("> " + entrada);
  // Exibe o prefixo "> " seguido da entrada atual do usuário.
char tecla = getKey();
  // Lê a tecla pressionada no teclado.
if (tecla == '*') { // Se a tecla '*' (confirmar) for pressionada:
if (entrada.length() == 0 && !inteiro) { // Se a entrada estiver vazia e não for um número inteiro (permite string vazia para decimal se não for inteiro).
  lcd.clear(); // Limpa o LCD.
    lcd.print("Preencha um valor!"); // Exibe mensagem de erro.
    delay(1000); // Pequeno atraso.
    continue;
  // Continua o loop para que o usuário possa tentar novamente.
}
return entrada; // Retorna a string de entrada.
  } else if (tecla == 'A' && entrada.length() > 0) { // Se a tecla 'A' (backspace) for pressionada e a entrada não estiver vazia:
entrada.remove(entrada.length() - 1);
  // Remove o último caractere da string de entrada.
} else if ((tecla >= '0' && tecla <= '9') || (tecla == '.' && decimal && entrada.indexOf('.') == -1)) { // Se a tecla for um dígito OU (for um ponto E for permitido decimal E não houver outro ponto):
entrada += tecla;
  // Adiciona a tecla à string de entrada.
} else if (tecla == '#' && entrada.length() == 0) { // Se a tecla '#' (cancelar/voltar) for pressionada e a entrada estiver vazia:
return "";
  // Retorna uma string vazia, indicando cancelamento.
}
delay(70); // Pequeno atraso para evitar leituras rápidas demais do teclado.
  }
}

// -------- Menu principal --------
void processarTeclaMenuPrincipal(char tecla); // Declaração da função.
void mostrarMenuPrincipal() { // Função para exibir e gerenciar o menu principal.
scanAtivo = false;
  // Garante que o flag de scan ativo esteja falso ao entrar no menu principal.
  while (true) { // Loop infinito para manter o menu principal ativo.
lcd.clear(); // Limpa o display LCD.
  lcd.print("A: Scan Salvo"); // Exibe a opção A: Scan Salvo.
lcd.setCursor(0, 1); // Move o cursor para a segunda linha.
  lcd.print("B: Scan Custom."); // Exibe a opção B: Scan Custom.
unsigned long tStart = millis();
  // Armazena o tempo de início para um timeout de exibição.
  while (millis() - tStart < 3000) { // Loop para aguardar uma tecla por 3 segundos.
  char tecla = getKey();
  // Lê a tecla pressionada.
  if (tecla != '\0') { // Se uma tecla foi pressionada:
    processarTeclaMenuPrincipal(tecla);
  // Processa a tecla.
    if (scanAtivo) return; // Se um scan foi ativado, sai da função do menu principal.
    break;
  // Sai do loop de espera de tecla.
  }
  if (millis() - ultimaVerificacaoTemp >= intervaloVerificacaoTemp) { // Verifica se é hora de verificar a temperatura.
  verificarTemperatura(); // Chama a função de verificação de temperatura.
  }
  delay(100); // Pequeno atraso.
}
delay(150); // Pequeno atrasi.

lcd.clear();
  // Limpa o display.
lcd.print("C: Configuracoes"); // Opção de configurações. Exibe a opção C: Configurações.
lcd.setCursor(0, 1);
  // Move o cursor.
lcd.print(""); // Linha vazia para o segundo item do menu.
tStart = millis();
  // Reinicia o timer para o próximo conjunto de opções.
  while (millis() - tStart < 3000) { // Loop de espera de tecla por 3 segundos.
  char tecla = getKey();
  // Lê a tecla.
  if (tecla != '\0') { // Se uma tecla foi pressionada:
    processarTeclaMenuPrincipal(tecla);
  // Processa a tecla.
    if (scanAtivo) return; // Se um scan foi ativado, sai.
    break;
  // Sai do loop de espera.
  }
  if (millis() - ultimaVerificacaoTemp >= intervaloVerificacaoTemp) { // Verifica a temperatura.
    verificarTemperatura();
  }
  delay(100); // Pequeno atraso.
}
delay(150); // Pequeno atraso.
  }
}

void processarTeclaMenuPrincipal(char tecla) { // Função para processar a tecla pressionada no menu principal.
  switch (tecla) { // Usa uma estrutura switch para lidar com diferentes teclas.
case 'A': iniciarScanSalvo(); break;
  // Se 'A', chama `iniciarScanSalvo()`.
case 'B': configurarScanPersonalizado(); break; // Se 'B', chama `configurarScanPersonalizado()`.
case 'C': mostrarMenuConfiguracoes(); break;
  // Chama o novo menu de configurações. Se 'C', chama `mostrarMenuConfiguracoes()`.
default: break;
  // Para qualquer outra tecla, não faz nada.
}
}

// -------- SD Card ----------
bool inicializarSD() { // Função para inicializar o módulo de cartão SD.
  lcd.clear(); // Limpa o display.
lcd.print("Iniciando SD..."); // Exibe mensagem de inicialização.
SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  // Inicializa a interface SPI com os pinos definidos para o SD.
  if (!SD.begin(SD_CS)) { // Tenta inicializar o cartão SD usando o pino Chip Select. Se falhar:
playSDErrorSound();
  // Adicionado som de erro. Toca um som de erro.
lcd.clear(); // Limpa o display.
lcd.print("    !!Erro!!");
  // Exibe mensagem de erro.
lcd.setCursor(0, 1); // Move o cursor.
lcd.print("  !CARTAO SD!"); // Indica Erro.
delay(2000);
  // Pequeno atraso.
lcd.clear(); // Limpa o display.
lcd.print("   Verifique:"); // Sugere verificar as conexões.
lcd.setCursor(0, 1);
  // Move o cursor.
lcd.print(" Conexões do SD"); // Sugere verificar as conexões.
delay(2500); // Pequeno atraso.
return false;
  // Retorna falso indicando falha na inicialização.
}
lcd.clear(); // Limpa o display.
lcd.print("---Cartao SD----"); // Exibe mensagem de sucesso.
  lcd.setCursor(0, 1); // Move o cursor.
lcd.print("---CONECTADO----"); // Exibe mensagem de sucesso.
delay(900); // Pequeno atraso.
return true;
  // Retorna verdadeiro indicando sucesso na inicialização.
}
bool criarArquivoSeguro(String filename) { // Função para criar um arquivo no SD, removendo um existente se necessário.
  if (SD.exists(filename.c_str())) { // Verifica se um arquivo com o mesmo nome já existe.
  if (!SD.remove(filename.c_str())) { // Se existir, tenta removê-lo. Se a remoção falhar:
Serial.println("SD: ERRO ao remover arquivo existente: " + filename);
  // Debug. Imprime mensagem de erro.
playSDErrorSound(); // Adicionado som de erro. Toca som de erro.
lcd.clear();
  // Limpa o display.
lcd.print("    !!Erro!!"); // Exibe mensagem de erro.
lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("Remover Arquivo!"); // Indica Erro.
delay(1500); // Pequeno atraso.
return false; // Retorna falso.
  }
Serial.println("SD: Arquivo existente removido: " + filename); // Debug. Imprime mensagem de sucesso na remoção.
}
File file = SD.open(filename.c_str(), FILE_WRITE);
  // Tenta abrir o arquivo no modo de escrita.
if (!file) { // Se a abertura do arquivo falhar:
Serial.println("SD: ERRO ao criar arquivo: " + filename);
  // Debug. Imprime mensagem de erro.
playSDErrorSound(); // Adicionado som de erro. Toca som de erro.
lcd.clear();
  // Limpa o display.
lcd.print("    !!Erro!!"); // Exibe mensagem de erro.
lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("Ao criar o Arq.!"); // Exibe mensagem de erro.
delay(1500); // Pequeno atraso.
return false; // Retorna falso.
  }
// ATUALIZADO: Novo cabeçalho para o cartão SD
if (file.println("Data,Hora,Angulo,Potencia RF") == 0) { // Escreve o cabeçalho no arquivo.
  // Se a escrita falhar:
Serial.println("SD: ERRO ao escrever cabeçalho no arquivo: " + filename); // Debug. Imprime mensagem de erro.
playSDErrorSound();
  // Adicionado som de erro. Toca som de erro.
lcd.clear(); // Limpa o display.
lcd.print("    !!Erro!!");
  // Exibe mensagem de erro.
lcd.setCursor(0, 1); // Move o cursor.
lcd.print("!Escrita Cabec.!"); // Exibe mensagem de erro.
file.close();
  // Fecha o arquivo.
delay(1500); // Pequeno atraso.
return false; // Retorna falso.
}
file.flush();
  // Garante que todos os dados em buffer sejam gravados no cartão.
file.close(); // Fecha o arquivo.
  Serial.println("SD: Arquivo " + filename + " criado com cabeçalho."); // Debug. Imprime mensagem de sucesso.
return true;
  // Retorna verdadeiro.
}

// ----------- Configuração scan personalizado com validações melhoradas -----------
void configurarScanPersonalizado() { // Função para permitir ao usuário configurar os parâmetros de um scan.
  lcd.clear(); // Limpa o display.
  lcd.print(" Config. Scan:"); // Exibe o título.

  float anguloTotalTemp;
  // Variável temporária para o ângulo total de varredura.
  while (true) { // Loop para obter e validar o ângulo total de varredura.
  String val1 = entradaDadosLCD("Amplitude SCAN:", true, false); // Solicita a entrada do ângulo total de varredura (permite decimal).
  if (val1 == "") { return; } // Volta para o menu principal se cancelar ('#').
    anguloTotalTemp = val1.toFloat();
  // Converte a entrada para float.
    if (anguloTotalTemp > 360.0) { // Valida se o ângulo total não excede 360 graus.
  lcd.clear(); // Limpa o display.
      lcd.print(" Angulo maximo:"); // Mensagem de erro.
      lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("   360 graus!"); // Complemento da mensagem.
      delay(1600); // Pequeno atraso.
      continue;
  // Continua o loop para nova entrada.
    }
    break;
  // Sai do loop se a entrada for válida.
  }

  float anguloPassoTemp;
  // Variável temporária para o ângulo de passo.
  while (true) { // Loop para obter e validar o ângulo de passo.
  String val2 = entradaDadosLCD("Angulo de Passo:", true, false); // Solicita a entrada do ângulo de passo (permite decimal).
  if (val2 == "") { return; } // Volta para o menu principal se cancelar.
    anguloPassoTemp = val2.toFloat();
  // Converte a entrada para float.
    if (anguloPassoTemp <= 0 || anguloPassoTemp > anguloTotalTemp) { // Valida se o passo é maior que 0 e não excede o ângulo total.
  lcd.clear(); // Limpa o display.
      lcd.print("Passo invalido!"); // Mensagem de erro.
      lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("0 < Passo <= " + String(anguloTotalTemp, 1)); // Exibe a condição de validade.
      delay(1600); // Pequeno atraso.
      continue;
  // Continua o loop.
    }
    break; // Sai do loop.
  }

  int leiturasPATemp;
  // Variável temporária para o número de leituras por ângulo.
  while (true) { // Loop para obter e validar o número de leituras por ângulo.
  String val3 = entradaDadosLCD("Dados/Passo:", false, true); // Solicita a entrada (apenas inteiro).
    if (val3 == "") { return;
  } // Volta para o menu principal se cancelar.
    leiturasPATemp = val3.toInt(); // Converte a entrada para inteiro.
  if (leiturasPATemp <= 0) { // Valida se o número de leituras é maior que 0.
      lcd.clear();
  // Limpa o display.
      lcd.print("!!Leituras > 0!!"); // Mensagem de erro.
      delay(1600); // Pequeno atraso.
      continue; // Continua o loop.
  }
    break; // Sai do loop.
  }

  // Variáveis globais que são atualizadas com os valores inseridos pelo usuário.
  // Isso garante que o Scan B (se executado sem salvar) use os valores inseridos.
  anguloTotal = anguloTotalTemp;
  // Atualiza a variável global `anguloTotal`.
  anguloPasso = anguloPassoTemp; // Atualiza a variável global `anguloPasso`.
  leiturasPA = leiturasPATemp;
  // Atualiza a variável global `leiturasPA`.
  Serial.println("NVS: Scan B: Globais atualizadas com entrada do usuario. leiturasPorAngulo: " + String(leiturasPA));
  // DEBUG.

  lcd.clear(); // Limpa o display.
  lcd.print("-Salvar config?-"); // Pergunta se o usuário deseja salvar as configurações.
  lcd.setCursor(0, 1);
  // Move o cursor.
  lcd.print("1:Sim      2:Nao"); // Exibe as opções.
  while (true) { // Loop para aguardar a escolha do usuário.
    char tecla = getKey(); // Lê a tecla.
  if (tecla == '1') { // Se '1' (Sim) for pressionado:
      // Salva na memória flash (os valores das globais já foram atualizados)
      preferences.putFloat("anguloTotal", anguloTotal);
  // Salva `anguloTotal` no NVS.
      preferences.putFloat("anguloPasso", anguloPasso); // Salva `anguloPasso` no NVS.
      preferences.putInt("leiturasPA", leiturasPA); // Salva `leiturasPA` no NVS.
  Serial.println("NVS: Scan B: Leituras por Angulo salvas (global): " + String(leiturasPA)); // DEBUG.
  // Força o commit para o flash e reabre a NVS para leituras futuras
      preferences.end();
  // Fecha a instância de preferências, forçando a gravação na flash.
      preferences.begin("scanConfig", false);
  // Reabre a instância de preferências para uso geral.
      Serial.println("NVS: Preferences committed and re-opened for Scan B save."); // DEBUG.
  lcd.clear(); // Limpa o display.
      lcd.print("!!Configuracao"); // Mensagem de confirmação.
      lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("         Salva!!"); // Mensagem de confirmação.
      delay(1200); // Pequeno atraso.
      break;
  // Sai do loop.
    } else if (tecla == '2' || tecla == '#') { // Se '2' (Não) ou '#' (Cancelar) for pressionado:
      // Os valores das globais já foram atualizados, apenas não salvamos na NVS.
  lcd.clear(); // Limpa o display.
      lcd.print("!!Configuracao"); // Mensagem de confirmação.
      lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("    Descartada!!"); // Mensagem de confirmação.
      delay(1200); // Pequeno atraso.
      break; // Sai do loop.
  }
    delay(70); // Pequeno atraso.
  }

  preferences.end(); // Fecha a instância global de preferences.
  preferences.begin("scanConfig", true);
  // Abre em modo de leitura para esta função (garante que os valores mais recentes sejam lidos).
  zeroPonto = preferences.getFloat("zeroPonto", 0.0); // Recarrega `zeroPonto`.
  rfFilterValue = preferences.getFloat("rfFilter", 0.0); // Recarrega o filtro RF.
  buzzerMuted = preferences.getBool("buzzerMuted", false);
  // Recarrega o estado do buzzer.
  preferences.end(); // Fecha a instância de preferências.
  preferences.begin("scanConfig", false);
  // Reabre em modo de escrita/leitura.
  Serial.println("NVS: Scan B: Configuracoes RECARREGADAS do NVS (incluindo RF filter): " + String(rfFilterValue));
  // DEBUG.


  // --- PREPARAÇÃO DO SCAN ---
  scanNumeroAtual++;
  // Incrementa o número do scan para o Google Sheets e SD.
  preferences.putInt("scanNumero", scanNumeroAtual);
  // Salva o novo número do scan no NVS.
  Serial.println("NVS: Scan B: Novo numero de scan (global): " + String(scanNumeroAtual));
  // DEBUG.

  char sheetNameBuffer[20]; // Buffer para o nome da aba do Sheets.
  sprintf(sheetNameBuffer, "Scan %02d", scanNumeroAtual);
  // Formata o nome da aba (ex: "Scan 01").
  currentScanSheetName = String(sheetNameBuffer); // Atribui ao nome da aba atual.

  lcd.clear();
  // Limpa o display.
  lcd.print("Gerando Arquivo"); // Mensagem de preparação.
  lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("     Drive/SD..."); // Indica que está preparando Drive e SD.
  delay(1500); // Pequeno atraso.
  // Cabeçalho para o Google Sheets
  std::vector<String> sheetHeaders = {"Data", "Hora", "Angulo", "Potencia RF"};
  // Define os cabeçalhos para o Sheets.
  if (WiFi.status() == WL_CONNECTED) { // Se o Wi-Fi estiver conectado:
      // ATUALIZADO: A chamada agora começa da coluna "A"
      montarCabecalho(currentScanSheetName, "A", sheetHeaders);
  // Monta o cabeçalho na aba do Sheets.
  } else {
      Serial.println("Sheets: WiFi desconectado. Não foi possível criar cabeçalho no Sheets.");
  // Mensagem de erro se Wi-Fi desconectado.
  }

  nomeArquivo = obterNomeArquivo();
  // Obtém o nome do arquivo para o SD.
  if (!criarArquivoSeguro(nomeArquivo)) { // Tenta criar o arquivo no SD.
  // Se falhar:
      lcd.clear(); // Limpa o display.
      lcd.print("    !!Erro!!");
  // Exibe mensagem de erro.
      lcd.setCursor(0, 1); // Move o cursor.
      lcd.print("  !CARTAO SD!"); // Indica Erro.
      delay(1500);
  // Pequeno atraso.
      return; // Retorna, impedindo o início do scan.
  }

  digitalWrite(MOTOR_EN_PIN, LOW);
  // Habilita o motor antes do scan (LOW = habilitado).
  delay(50); // Pequeno atraso para o driver do motor inicializar.
  digitalWrite(MOTOR_DIR_PIN, scanSentidoHorario ? HIGH : LOW); // Define a direção do motor.
  scanAtivo = true;
  // Define o flag `scanAtivo` como verdadeiro.
  primeiraExecucao = true; // Define `primeiraExecucao` como verdadeiro para o `executarScan`.
  playScanStartSound();
  // Adicionado som de início de scan. Toca o som de início de scan.
}

// ------------ Funções para controle de motor -----------
void moverMotorPasso(bool sentidoHorario, int velocidade) { // Função para mover o motor de passo um único passo.
  digitalWrite(MOTOR_DIR_PIN, sentidoHorario ? HIGH : LOW); // Define a direção do motor (HIGH para horário, LOW para anti-horário).
digitalWrite(MOTOR_STEP_PIN, HIGH);
  // Envia um pulso HIGH para o pino STEP.
delayMicroseconds(velocidade); // Espera pela duração do pulso HIGH (define a velocidade).
  digitalWrite(MOTOR_STEP_PIN, LOW); // Envia um pulso LOW para o pino STEP.
delayMicroseconds(velocidade); // Espera pela duração do pulso LOW.
}

int ajustarVelocidade(float diferenca) { // Função para ajustar a velocidade do motor com base na diferença de ângulo.
  float abs_diferenca = abs(diferenca); // Calcula o valor absoluto da diferença de ângulo.
  if (abs_diferenca > 20.0) { // Se a diferença for maior que 20 graus.
        return 5;
  // Retorna uma velocidade muito rápida (menor delay).
    } else if (abs_diferenca > 15.0) { // Se a diferença for maior que 15 graus.
  return 50; // Retorna uma velocidade rápida.
    } else if (abs_diferenca > 10.0) { // Se a diferença for maior que 10 graus.
  return 500; // Retorna uma velocidade média-rápida.
    } else if (abs_diferenca > 5.0) { // Se a diferença for maior que 5 graus.
  return 5000; // Retorna uma velocidade média.
    } else if (abs_diferenca > 3.0) { // Se a diferença for maior que 3 graus.
  return 15000; // Retorna uma velocidade média-lenta.
    } else if (abs_diferenca > 1.0) { // Se a diferença for maior que 1 grau.
  return 30000; // Retorna uma velocidade lenta.
    } else { // Se a diferença for 1 grau ou menos.
  return 50000; // Retorna uma velocidade muito lenta (maior delay).
  }
}

// --- FUNÇÃO CORRIGIDA PARA USAR O CAMINHO MAIS CURTO AO IR PARA O ZERO NO INÍCIO DO SCAN ---
bool moverMotorParaAnguloPreciso(float anguloAlvo, bool mostrarNoLCD = true) {
    bool sentidoDesejado;

    // --- LÓGICA DE DIRECIONAMENTO CORRIGIDA ---
    // Se o objetivo é ir para o Ponto Zero (início do scan), usa a lógica de caminho mais curto.
    if (anguloAlvo == 0.0) {
        float anguloAtual = converterParaAnguloRelativo(getAnguloFiltrado());
        if (anguloAtual > 330.0) { // Sua sugestão: se está muito perto do zero, vai no sentido horário
            sentidoDesejado = true; // Horário
        } else {
            sentidoDesejado = false; // Anti-horário
        }
    } else {
        // Para todos os outros ângulos DURANTE o scan, segue a direção global do scan.
        sentidoDesejado = scanSentidoHorario;
    }
    
    const float TOLERANCIA_ANGULO = 0.7;
    const float TOLERANCIA_ESTABILIZACAO = 0.5;
    unsigned long angleSearchStartTime = millis();

    // Lógica anti-torção para detectar volta completa
    float anguloInicial = converterParaAnguloRelativo(getAnguloFiltrado());
    float anguloPercorrido = 0;
    float ultimoAngulo = anguloInicial;

    while (true) {
        char tecla = getKey();
        if (tecla == '#') {
            lcd.clear();
            lcd.print("---Cancelado!---");
            delay(1000);
            return false;
        }
        if (millis() - angleSearchStartTime > 60000) { // 60 segundos de timeout
            playAngleNotFoundSound();
            lcd.clear();
            lcd.print("..Angulo");
            lcd.setCursor(0, 1);
            lcd.print("nao encontrado..");
            delay(1500);
            return false;
        }

        float anguloAtualRelativo = converterParaAnguloRelativo(getAnguloFiltrado());
        
        // Atualiza o ângulo total percorrido para detectar falhas
        float diff_percorrido = anguloAtualRelativo - ultimoAngulo;
        if (diff_percorrido > 180.0) diff_percorrido -= 360.0;
        if (diff_percorrido < -180.0) diff_percorrido += 360.0;
        anguloPercorrido += abs(diff_percorrido);
        ultimoAngulo = anguloAtualRelativo;

        // Verificação de segurança para volta completa
        if (anguloPercorrido > 370.0) {
            Serial.println("ANTI-TWIST: Volta completa detectada! Retornando ao Zero.");
            lcd.clear();
            lcd.print("!Volta Completa!");
            lcd.setCursor(0, 1);
            lcd.print("Retornando Zero");
            playGenericErrorSound();
            delay(1500);
            irParaPontoZero();
            return false;
        }

        // Condição de parada: ângulo alvo alcançado
        if (abs(anguloAtualRelativo - anguloAlvo) <= TOLERANCIA_ANGULO + TOLERANCIA_ESTABILIZACAO) {
            delay(100);
            anguloAtualRelativo = converterParaAnguloRelativo(getAnguloFiltrado());
            if (abs(anguloAtualRelativo - anguloAlvo) <= TOLERANCIA_ANGULO) {
                return true;
            }
        }

        // CÁLCULO da distância restante no sentido desejado
        float remaining_diff;
        if (sentidoDesejado) { // Sentido Horário
            float diff = anguloAlvo - anguloAtualRelativo;
            remaining_diff = (diff < 0) ? diff + 360.0 : diff;
        } else { // Sentido Anti-Horário
            float diff = anguloAtualRelativo - anguloAlvo;
            remaining_diff = (diff < 0) ? diff + 360.0 : diff;
        }

        int velocidade = ajustarVelocidade(remaining_diff);
        moverMotorPasso(sentidoDesejado, velocidade);
        
        if (mostrarNoLCD && millis() % 200 < 100) {
            lcd.setCursor(0, 1);
            lcd.print("Ang: " + String(anguloAtualRelativo, 1) + "/" + String(anguloAlvo, 1) + "   ");
        }
    }
}

bool irParaPontoZero() {
    lcd.clear();
    lcd.print("Movendo para o");
    lcd.setCursor(0, 1);
    lcd.print("      Ponto Zero");
    
    const float TOLERANCIA_ZERO = 0.7;
    const unsigned long tempoMaximoTotal = 60000; // Timeout de 60s
    unsigned long inicioTotal = millis();

    float anguloInicial = converterParaAnguloRelativo(getAnguloFiltrado());
    float anguloPercorrido = 0;
    float ultimoAngulo = anguloInicial;

    // --- LÓGICA DE EFICIÊNCIA SUGERIDA PELO USUÁRIO ---
    bool sentidoDeBusca; // true = horário, false = anti-horário
    if (anguloInicial > 330.0) {
        sentidoDeBusca = true; 
    } else {
        sentidoDeBusca = false;
    }

    while (millis() - inicioTotal < tempoMaximoTotal) {
        char tecla = getKey();
        if (tecla == '#') {
            lcd.clear();
            lcd.print("---Cancelado!---");
            delay(1000);
            return false;
        }

        moverMotorPasso(sentidoDeBusca, 5000); 
        
        float anguloAtual = converterParaAnguloRelativo(getAnguloFiltrado());

        // Calcula a distância percorrida de forma segura
        float diff = anguloAtual - ultimoAngulo;
        if (diff > 180.0) diff -= 360.0;
        if (diff < -180.0) diff += 360.0;
        anguloPercorrido += abs(diff);
        ultimoAngulo = anguloAtual;

        if (millis() % 200 < 100) {
            lcd.setCursor(0, 1);
            lcd.print("Buscando: " + String(anguloAtual, 1) + "  ");
        }

        // Condição de sucesso: encontrou o ponto zero
        if (abs(anguloAtual - 0.0) <= TOLERANCIA_ZERO) {
            // CONDIÇÃO DE SEGURANÇA FINAL: só é sucesso se não deu uma volta completa
            if (anguloPercorrido < 350.0) {
                delay(500); // Pausa para estabilizar
                anguloAtual = converterParaAnguloRelativo(getAnguloFiltrado());
                if (abs(anguloAtual - 0.0) <= TOLERANCIA_ZERO) {
                    lcd.clear();
                    lcd.print("-Zero alcancado-");
                    delay(1000);
                    return true; // SUCESSO REAL!
                }
            } else {
                // Encontrou o zero, mas depois de girar demais. É uma falha.
                playAngleNotFoundSound();
                lcd.clear();
                lcd.print("!Volta Completa!");
                lcd.setCursor(0, 1);
                lcd.print(" Falha ao buscar 0");
                delay(2000);
                return false; // FALHA DE SEGURANÇA!
            }
        }
        
        // Condição de falha por distância (redundante mas seguro)
        if (anguloPercorrido >= 360.0) {
            playAngleNotFoundSound();
            lcd.clear();
            lcd.print("!Volta Completa!");
            lcd.setCursor(0, 1);
            lcd.print("Reposicionando...");
            delay(1500);
            
            // Tenta voltar para o ponto inicial
            unsigned long startReturn = millis();
            bool sentidoOposto = !sentidoDeBusca;
            while(abs(converterParaAnguloRelativo(getAnguloFiltrado()) - anguloInicial) > TOLERANCIA_ZERO && millis() - startReturn < 30000){
                 moverMotorPasso(sentidoOposto, 5000); 
            }
            return false; // Falha após uma volta completa
        }
    }

    lcd.clear();
    lcd.print("-Tempo esgotado-");
    lcd.setCursor(0, 1);
    lcd.print("Tente novamente!");
    playAngleNotFoundSound();
    delay(2000);
    return false;
}

void executarScan() { // Função principal que gerencia a execução do scan.
  static EstadoScan estadoAtual = POSICIONANDO; // Variável para manter o estado do scan entre chamadas.
static float anguloDestino = 0.0;
  // Variável para o ângulo de destino.
static unsigned long tempoInicioEstado = 0;
  // Variável para o tempo de início do estado.
static bool primeiraExecucao = true; // Variável para a primeira execução.
  const float TOLERANCIA_SCAN = 0.7; // Tolerância de ângulo para o scan.

char tecla = getKey();
  // Lê a tecla pressionada.
if (tecla == '#') { // Se '#' (cancelar) for pressionado:
Serial.println("Scan: # pressionado. Cancelando scan.");
  // Mensagem de depuração.
lcd.clear(); // Limpa o display.
lcd.print("---Cancelando---"); // Mensagem de cancelamento.
lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("------SCAN------"); // Mensagem de cancelamento.
delay(1000); // Pequeno atraso.
finalizarScan(); // Chama a função para finalizar o scan.
  estadoAtual = POSICIONANDO; // Reseta o estado para posicionando.
primeiraExecucao = true; // Reseta a flag de primeira execução.
return;
  // Retorna.
}

if (primeiraExecucao) { // Se for a primeira execução da função:
anguloDestino = 0.0;
  // Define o ângulo de destino inicial como 0.0.
estadoAtual = POSICIONANDO; // Define o estado inicial como POSICIONANDO.
  primeiraExecucao = false; // Reseta a flag de primeira execução.
lcd.clear(); // Limpa o display.
lcd.print("-Iniciando SCAN-");
  // Mensagem de início de scan.
lcd.setCursor(0, 1); // Move o cursor.
lcd.print("..Posicionando.."); // Mensagem de posicionamento.
  Serial.println("Scan: Estado inicial: POSICIONANDO em angulo 0."); // Mensagem de depuração.

tempoInicioEstado = millis();
  // Armazena o tempo de início do estado.
return; // Retorna.
  }

switch (estadoAtual) { // Usa uma estrutura switch para gerenciar os diferentes estados do scan.
  case POSICIONANDO: // Estado de posicionamento do motor.
Serial.println("Scan: Posicionando motor para angulo: " + String(anguloDestino, 1));
  // Mensagem de depuração.
if (moverMotorParaAnguloPreciso(anguloDestino)) { // Tenta mover o motor para o ângulo de destino.
  // Se bem-sucedido:
    Serial.println("Scan: Motor posicionado. Indo para ESTABILIZANDO."); // Mensagem de depuração.
    estadoAtual = ESTABILIZANDO;
  // Muda o estado para ESTABILIZANDO.
    tempoInicioEstado = millis(); // Atualiza o tempo de início do estado.
    lcd.clear();
  // Limpa o display.
    lcd.print("Angulo: " + String(anguloDestino, 1)); // Exibe o ângulo.
    lcd.setCursor(0, 1); // Move o cursor.
    lcd.print("Estabilizando...");
  // Mensagem de estabilização.
} else { // Se a movimentação falhar (cancelada ou timeout):
    Serial.println("Scan: Posicionamento cancelado pelo usuário ou falha.");
  // Mensagem de depuração.
    finalizarScan(); // Finaliza o scan.
    estadoAtual = POSICIONANDO; // Reseta o estado.
    primeiraExecucao = true;
  // Reseta a flag.
    return; // Retorna.
}
break; // Sai do switch.

case ESTABILIZANDO: // Estado de estabilização do motor.
  if (millis() - tempoInicioEstado >= 2000) { // Se 2 segundos se passaram desde o início do estado:
    float anguloAtualRelativo = converterParaAnguloRelativo(getAnguloFiltrado());
  // Obtém o ângulo atual filtrado e relativo.
    Serial.println("Scan: Estabilização completa. Angulo atual: " + String(anguloAtualRelativo, 1) + ", Alvo: " + String(anguloDestino, 1));
  // Mensagem de depuração.
    if (abs(anguloAtualRelativo - anguloDestino) <= TOLERANCIA_SCAN) { // Se o ângulo atual estiver dentro da tolerância do alvo:
      tempoInicioEstado = millis();
  // Atualiza o tempo de início do estado.
      lastDataCollectionTime = millis(); // Atualiza o tempo da última coleta de dados.
  leiturasColetadas = 0; // Reseta o contador de leituras coletadas.
      estadoAtual = COLETANDO_DADOS; // Muda o estado para COLETANDO_DADOS.
      lcd.clear();
  // Limpa o display.
      lcd.print("Angulo: " + String(anguloDestino, 1)); // Exibe o ângulo.
      lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("Coletando: 0/" + String(leiturasPA)); // Exibe o progresso da coleta.
      Serial.println("Scan: Entrando em COLETANDO_DADOS. Leituras por angulo: " + String(leiturasPA));
  // Mensagem de depuração.
    } else { // Se o ângulo desviou da tolerância após a estabilização:
      Serial.println("Scan: Angulo desviou. Reposicionando.");
  // Mensagem de depuração.
      estadoAtual = POSICIONANDO; // Volta para o estado POSICIONANDO para tentar novamente.
      tempoInicioEstado = millis();
  // Atualiza o tempo de início do estado.
      lcd.clear(); // Limpa o display.
      lcd.print("Reposicionando.."); // Mensagem de reposicionamento.
      lcd.setCursor(0, 1);
  // Move o cursor.
      lcd.print("Angulo: " + String(anguloDestino, 1)); // Exibe o ângulo.
  }
  } else { // Se ainda não passou o tempo de estabilização:
    int tempoRestante = (2000 - (millis() - tempoInicioEstado)) / 1000 + 1;
  // Calcula o tempo restante.
    lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("Alinhando: " + String(tempoRestante) + "s    "); // Exibe o tempo restante de estabilização.
  }
  break;
  // Sai do switch.

case COLETANDO_DADOS: // Estado de coleta de dados.
  if (millis() - lastDataCollectionTime >= 1000 && leiturasColetadas < leiturasPA) { // Se 1 segundo passou desde a última coleta E ainda há leituras a serem feitas:
      lastDataCollectionTime = millis();
  // Atualiza o tempo da última coleta.

      int potenciaRF_raw = analogRead(RF_SENSOR_PIN); // Lê o valor analógico bruto do sensor RF.
  // APLICAÇÃO DO FILTRO RF: Se a leitura for menor que o filtro, zera. Senão, subtrai o filtro.
  int potenciaRF = (potenciaRF_raw < rfFilterValue) ? 0 : (potenciaRF_raw - (int)rfFilterValue); // Aplica o filtro RF.
  // --- DEBUG PRINTS ADICIONADOS AQUI ---
      Serial.println("DEBUG RF: rfFilterValue (filtro): " + String(rfFilterValue));
  // Imprime o valor do filtro RF.
      Serial.println("DEBUG RF: potenciaRF_raw (bruta): " + String(potenciaRF_raw)); // Imprime a potência RF bruta.
  Serial.println("DEBUG RF: potenciaRF (filtrada): " + String(potenciaRF)); // Imprime a potência RF filtrada.
  // --- FIM DEBUG PRINTS ---

      sensors.requestTemperatures(); // Solicita a leitura de temperatura.
  float temp = sensors.getTempCByIndex(0); // Obtém a temperatura (variável `temp` não utilizada diretamente, mas a leitura é feita).
  float anguloAtualRelativo = converterParaAnguloRelativo(getAnguloFiltrado()); // Obtém o ângulo atual filtrado e relativo.

      time_t now; // Variável para o tempo.
  struct tm timeinfo; // Estrutura para informações de data/hora.
      char dateBuffer[15]; // Buffer para a data.
      char timeBuffer[15];
  // Buffer para a hora.

      String dataStr = ""; // String para a data formatada.
      String horaStr = "";
  // String para a hora formatada.

      if (getLocalTime(&timeinfo)) { // Se a hora NTP estiver disponível:
          strftime(dateBuffer, sizeof(dateBuffer), "%d/%m/%Y", &timeinfo);
  // Formata a data.
          strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", &timeinfo); // Formata a hora.
          dataStr = String(dateBuffer);
  // Converte a data para String.
          horaStr = String(timeBuffer); // Converte a hora para String.
  } else { // Se a hora NTP não estiver disponível:
          dataStr = "N/A";
  // Define data como "N/A".
          horaStr = "N/A"; // Define hora como "N/A".
          Serial.println("NTP: Hora não disponível. Usando N/A.");
  // Mensagem de depuração.
      }

      // PPrepara os dados para o GOOGLE SHEETS 
      std::vector<String> dadosParaSheets;
  // Cria um vetor de Strings para os dados do Sheets.
      dadosParaSheets.push_back(dataStr); // Adiciona a data.
      dadosParaSheets.push_back(horaStr);
  // Adiciona a hora.
      dadosParaSheets.push_back(String(anguloAtualRelativo, 1)); // Adiciona o ângulo (com 1 casa decimal).
      dadosParaSheets.push_back(String(potenciaRF)); // Adiciona a potência RF.
  escreverEmLista(currentScanSheetName, dadosParaSheets); // Envia os dados para o Google Sheets.
  // Prepara os dados para o cartão SD
      File file = SD.open(nomeArquivo.c_str(), FILE_APPEND);
  // Abre o arquivo SD no modo de anexar.
      if (file) { // Se o arquivo foi aberto com sucesso:
        String linha = dataStr + "," + horaStr + "," + // Constrói a linha de dados para o SD.
  String(anguloAtualRelativo, 1) + "," + String(potenciaRF);
        file.println(linha); // Escreve a linha no arquivo.
        file.flush();
  // Garante que os dados sejam gravados.
        file.close(); // Fecha o arquivo.
        Serial.println("SD: Dados salvos: " + linha);
  // Mensagem de depuração.
      } else { // Se o arquivo não pôde ser aberto:
        Serial.println("SD: Erro ao abrir arquivo para escrita!");
  // Mensagem de erro.
        playSDErrorSound(); // Adicionado som de erro no SD. Toca som de erro.
  }
      leiturasColetadas++; // Incrementa o contador de leituras coletadas.
  Serial.println("Scan: Coletando leitura " + String(leiturasColetadas) + " de " + String(leiturasPA) + " para o angulo " + String(anguloDestino, 1));
  // Mensagem de depuração.
  }

  lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("Coletando: " + String(leiturasColetadas) + "/" + String(leiturasPA) + "    "); // Exibe o progresso da coleta.
  if (leiturasColetadas >= leiturasPA) { // Se todas as leituras para o ângulo atual foram coletadas:
    Serial.println("Scan: Leituras completas para angulo " + String(anguloDestino, 1) + ". Indo para AVANCANDO.");
  // Mensagem de depuração.
    estadoAtual = AVANCANDO; // Muda o estado para AVANCANDO.
    tempoInicioEstado = millis();
  // Atualiza o tempo de início do estado.
    lcd.clear(); // Limpa o display.
    lcd.print("Dados coletados"); // Mensagem de dados coletados.
  lcd.setCursor(0, 1); // Move o cursor.
    lcd.print("Avancando..."); // Mensagem de avanço.
  }
  break; // Sai do switch.
  case AVANCANDO: // Estado de avanço para o próximo ângulo.
  anguloDestino += anguloPasso;
  // Incrementa o ângulo de destino pelo ângulo de passo.
  Serial.println("Scan: Angulo de destino atualizado para: " + String(anguloDestino, 1));
  // Mensagem de depuração.
  if (anguloDestino > anguloTotal + 0.1) { // Se o ângulo de destino exceder o ângulo total (com uma pequena margem):
    Serial.println("Scan: Angulo Total atingido. Finalizando Scan.");
  // Mensagem de depuração.
    finalizarScan(); // Finaliza o scan.
    estadoAtual = POSICIONANDO; // Reseta o estado.
    primeiraExecucao = true;
  // Reseta a flag.
    return; // Retorna.
  }
  estadoAtual = POSICIONANDO;
  // Muda o estado para POSICIONANDO (para o próximo ângulo).
  tempoInicioEstado = millis();
  // Atualiza o tempo de início do estado.
  lcd.clear(); // Limpa o display.
  lcd.print("Proximo Angulo.."); // Mensagem de próximo ângulo.
  lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("Angulo: " + String(anguloDestino, 1)); // Exibe o próximo ângulo.
  break;
  // Sai do switch.
}
}

void finalizarScan() {
    scanAtivo = false;
    playScanEndSound();

    lcd.clear();
    lcd.print("Finalizando...");
    lcd.setCursor(0, 1);
    lcd.print("Retornando Zero");

    // --- LÓGICA ESPECIAL PARA SCANS DE 360° ---
    if (anguloTotal >= 359.0) { // Se o scan foi de 360 graus...
        // Força o retorno SEMPRE no sentido anti-horário para "desenrolar" o cabo.
        
        // 1. Move um pouco para sair do ponto 0, garantindo que o laço de retorno execute.
        for (int i=0; i<100; i++) {
            moverMotorPasso(false, 5000); // false = anti-horário
        }
        
        // 2. Agora, executa o laço de retorno completo até encontrar o zero.
        unsigned long startTime = millis();
        while (abs(converterParaAnguloRelativo(getAnguloFiltrado()) - 0.0) > 0.7 && millis() - startTime < 60000) {
            float anguloAtual = converterParaAnguloRelativo(getAnguloFiltrado());
            float diff = anguloAtual; // Em um retorno anti-horário, a distância para o 0 é o próprio ângulo.
            int velocidade = ajustarVelocidade(diff);
            moverMotorPasso(false, velocidade); // Garante o sentido anti-horário
        }

    } else {
        // --- Lógica normal para scans com menos de 360° ---
        bool sentidoOposto = !scanSentidoHorario;
        unsigned long startTime = millis();
        while (abs(converterParaAnguloRelativo(getAnguloFiltrado()) - 0.0) > 0.7 && millis() - startTime < 60000) {
            float anguloAtual = converterParaAnguloRelativo(getAnguloFiltrado());
            float diff;
            if (sentidoOposto) { // Se o retorno for horário
                diff = 360.0 - anguloAtual;
            } else { // Se o retorno for anti-horário
                diff = anguloAtual;
            }
            int velocidade = ajustarVelocidade(diff);
            moverMotorPasso(sentidoOposto, velocidade);
        }
    }

    // O resto da função continua normalmente
    lcd.clear();
    lcd.print("Scan finalizado!");
    lcd.setCursor(0, 1);
    lcd.print("--Dados salvos--");
    delay(1500);

    lcd.clear();
    lcd.print("Amplitude: " + String(anguloTotal, 1));
    lcd.setCursor(0, 1);
    lcd.print("Dados/Passo: " + String(leiturasPA));
    delay(2000);

    lcd.clear();
    lcd.print("--Dados Salvos--");
    lcd.setCursor(4, 1);
    lcd.print(currentScanSheetName);
    delay(2000);
}


// ------------- Definir Ponto Zero -------------
void definirPontoZero() { // Função para permitir ao usuário ajustar e definir o ponto zero do sensor de ângulo.
  lcd.clear(); // Limpa o display.
lcd.print("-Redefinir Zero-"); // Mensagem de ajuste do zero.
lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("A:HOR B:ANTI"); // Instruções para o usuário (sentido horário/anti-horário).
delay(2000); // Pequeno atraso.
  const int velocidades[4] = {2000, 50, 10, 5}; // Array de valores de delay para diferentes velocidades do motor (menor valor = mais rápido).
  int velocidadeAtual = 0; // Índice da velocidade atual, inicializado como a mais lenta.
digitalWrite(MOTOR_EN_PIN, LOW);
  // Garante que o motor esteja habilitado para controle manual.
delay(50); // Pequeno atraso para o driver do motor inicializar.
  while (true) { // Loop infinito para o ajuste do ponto zero.
float angulo = getAnguloFiltrado();
  // Obtém o ângulo atual filtrado.

lcd.setCursor(0, 0); // Move o cursor.
  lcd.print("Angulo: " + String(angulo, 1) + "      "); // Exibe o ângulo atual.

lcd.setCursor(0, 1);
  // Move o cursor.
lcd.print("Velocidade: " + String(velocidadeAtual + 1) + "    ");
  // Exibe o nível de velocidade atual.

char tecla = getRawKey();
  // Lê a tecla pressionada (sem debounce para controle responsivo).
  if (tecla >= '1' && tecla <= '4') { // Se uma tecla de velocidade (1-4) for pressionada:
  velocidadeAtual = tecla - '1';
  // Converte o caractere para o índice da velocidade (0-3).
  lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("Velocidade: " + String(velocidadeAtual + 1) + "    "); // Atualiza a exibição da velocidade.
  }

if (tecla == 'A') { // Se 'A' (horário) for pressionado:
  moverMotorPasso(true, velocidades[velocidadeAtual]);
  // Move o motor um passo no sentido horário com a velocidade selecionada.
  } else if (tecla == 'B') { // Se 'B' (anti-horário) for pressionado:
  moverMotorPasso(false, velocidades[velocidadeAtual]);
  // Move o motor um passo no sentido anti-horário com a velocidade selecionada.
  } else if (tecla == '*') { // Se '*' (confirmar) for pressionado:
  zeroPonto = angulo;
  // Define o `zeroPonto` com o ângulo atual.

  preferences.putFloat("zeroPonto", zeroPonto); // Salva o `zeroPonto` no NVS.
  Serial.println("NVS: Ponto zero definido e salvo (global): " + String(zeroPonto, 2)); // Mensagem de depuração.

  preferences.end();
  // Fecha a instância de preferências para forçar a gravação.
  preferences.begin("scanConfig", false);
  // Reabre a instância de preferências para uso geral.
  Serial.println("NVS: Preferences committed and re-opened for zero point save.");
  // Mensagem de depuração.

  lcd.clear(); // Limpa o display.
  lcd.print(" Zero definido!"); // Mensagem de confirmação.
  lcd.setCursor(0, 1);
  // Move o cursor.
  lcd.print("Angulo: " + String(angulo, 1)); // Exibe o ângulo definido como zero.
  delay(1500); // Pequeno atraso.
  digitalWrite(MOTOR_EN_PIN, HIGH); // Desabilita o motor após o ajuste (HIGH = desabilitado).
  delay(50);
  // Adiciona um pequeno atraso para o driver do motor.
  return; // Retorna para o menu de configurações.
  } else if (tecla == '#') { // Se '#' (cancelar) for pressionado:
  Serial.println("NVS: Definicao de ponto zero cancelada.");
  // Mensagem de depuração.
  lcd.clear(); // Limpa o display.
  lcd.print("Redifinicao Zero"); // Mensagem de cancelamento.
  lcd.setCursor(0, 1);
  // Move o cursor.
  lcd.print("---Cancelado----"); // Mensagem de cancelamento.
  delay(1000); // Pequeno atraso.
  digitalWrite(MOTOR_EN_PIN, HIGH);
  // Desabilita o motor após o cancelamento.
  delay(50); // Adiciona um pequeno atraso para o driver do motor.
  return;
  // Retorna para o menu de configurações.
}
delay(10); // Pequeno atraso para o loop.
  }
}

// ============ Menu Status WiFi ============
void mostrarStatusWifi() { // Função para exibir o status da conexão Wi-Fi.
lcd.clear();
  // Limpa o display.
String ssid = WiFi.SSID(); // Obtém o SSID da rede conectada.
  if (ssid.length() == 0) ssid = "Sem rede"; // Se o SSID for vazio, define como "Sem rede".
  bool conectado = (WiFi.status() == WL_CONNECTED); // Verifica se o Wi-Fi está conectado.
  while (true) { // Loop infinito para exibir o status.
lcd.setCursor(0, 0); // Move o cursor.
lcd.print("SSID:"); // Exibe "SSID:".
  lcd.setCursor(5, 0); // Move o cursor.
lcd.print(ssid.substring(0, 11)); // Exibe os primeiros 11 caracteres do SSID.
lcd.setCursor(0, 1);
  // Move o cursor.
if (conectado) { // Se conectado:
lcd.print("---Conectado!---"); // Exibe "Conectado".
} else { // Se desconectado:
lcd.print("--Desconectado--");
  // Exibe "Desconectado".
}
char tecla = getKey(); // Lê a tecla.
if (tecla == '#') break;
  // Retorna para o menu anterior se '#' for pressionado.
delay(200); // Pequeno atraso.
}
lcd.clear(); // Limpa o display.
lcd.print("...Retornando...");
  // Mensagem de retorno.
delay(500); // Pequeno atraso.
}

// --- iniciarScanSalvo ---
void iniciarScanSalvo() { // Função para iniciar um scan usando as configurações salvas no NVS.
  // Incrementa o número do scan para o Google Sheets e SD
    // Este é um número de scan, não um parâmetro de configuração em si,
    // então ele sempre incrementa e é salvo.
  scanNumeroAtual++; // Incrementa o número do scan.
    preferences.putInt("scanNumero", scanNumeroAtual); // Salva o novo número do scan no NVS.
  Serial.println("NVS: Scan A: Novo numero de scan (global): " + String(scanNumeroAtual)); // Mensagem de depuração.
  // --- IMPORTANTE: Carrega os valores de configuração persistentes do NVS ---
    // Força o fechamento e reabertura das preferências para garantir a leitura dos valores mais recentes gravados em flash.
  preferences.end(); // Fecha a instância global de preferences.
    preferences.begin("scanConfig", true); // Abre em modo de leitura para esta função.
  anguloTotal = preferences.getFloat("anguloTotal", 180.0); // Carrega `anguloTotal` (com padrão).
    anguloPasso = preferences.getFloat("anguloPasso", 5.0); // Carrega `anguloPasso` (com padrão).
  leiturasPA = preferences.getInt("leiturasPA", 1); // Carrega `leiturasPA` (com padrão).
    zeroPonto = preferences.getFloat("zeroPonto", 0.0); // Carrega `zeroPonto` (com padrão).
  rfFilterValue = preferences.getFloat("rfFilter", 0.0); // Carrega o filtro RF (com padrão).
    buzzerMuted = preferences.getBool("buzzerMuted", false);
  // Carrega o estado do buzzer (com padrão).
    preferences.end(); // Fecha a instância de preferências.
  // Reabre a instância de preferências para uso geral no loop principal (em modo de escrita/leitura)
    // Isso é importante porque outras funções podem precisar escrever na NVS ou lê-la de forma não-explícita.
  preferences.begin("scanConfig", false); // Reabre em modo de escrita/leitura.


    Serial.println("NVS: Scan A: Usando configuracoes CARREGADAS DO NVS:"); // Mensagem de depuração.
  Serial.println("NVS: Scan A:   anguloTotal=" + String(anguloTotal)); // Exibe `anguloTotal`.
    Serial.println("NVS: Scan A:   anguloPasso=" + String(anguloPasso));
  // Exibe `anguloPasso`.
    Serial.println("NVS: Scan A:   leiturasPA=" + String(leiturasPA)); // Exibe `leiturasPA`.
  Serial.println("NVS: Scan A:   zeroPonto=" + String(zeroPonto)); // Exibe `zeroPonto`.
    Serial.println("NVS: Scan A:   rfFilterValue=" + String(rfFilterValue));
  // Exibe `rfFilterValue`.
    Serial.println("NVS: Scan A:   buzzerMuted=" + String(buzzerMuted)); // Exibe `buzzerMuted`.


    char sheetNameBuffer[20];
  // Buffer para o nome da aba do Sheets.
    sprintf(sheetNameBuffer, "Scan %02d", scanNumeroAtual); // Formata o nome da aba.
  currentScanSheetName = String(sheetNameBuffer); // Atribui ao nome da aba atual.

    lcd.clear(); // Limpa o display.
    lcd.print("Criando Arquivo");
  // Mensagem de criação de arquivo.
    lcd.setCursor(0, 1); // Move o cursor.
    lcd.print("     (....)");
  // Indica que está criando.
    delay(1500); // Pequeno atraso.

    // Cabeçalho para o Google Sheets
    std::vector<String> sheetHeaders = {"Data", "Hora", "Angulo", "Potencia RF"};
  // Define os cabeçalhos.
    if (WiFi.status() == WL_CONNECTED) { // Se o Wi-Fi estiver conectado:
        montarCabecalho(currentScanSheetName, "A", sheetHeaders);
  // Monta o cabeçalho.
    } else {
        Serial.println("Sheets: WiFi desconectado. Não foi possível criar cabeçalho no Sheets.");
  // Mensagem de erro.
    }

    nomeArquivo = obterNomeArquivo(); // Obtém o nome do arquivo para o SD.
  if (!criarArquivoSeguro(nomeArquivo)) { // Tenta criar o arquivo no SD. Se falhar:
        lcd.clear();
  // Limpa o display.
        lcd.print("    !!Erro!!"); // Exibe mensagem de erro.
        lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("  !CARTAO SD!"); // Indica Erro.
        delay(1500); // Pequeno atraso.
        return; // Retorna.
    }

    digitalWrite(MOTOR_EN_PIN, LOW);
  // Habilita o motor.
    delay(50); // Pequeno atraso.
    digitalWrite(MOTOR_DIR_PIN, scanSentidoHorario ? HIGH : LOW); // Define a direção.
  scanAtivo = true; // Define `scanAtivo` como verdadeiro.
    primeiraExecucao = true; // Define `primeiraExecucao` como verdadeiro.
    playScanStartSound();
  // Toca som de início de scan.
}

// --- Segundo Menu: Configurações ---
void mostrarMenuConfiguracoes() { // Função para exibir e gerenciar o menu de configurações.
  while (true) { // Loop infinito para manter o menu ativo.
        lcd.clear(); // Limpa o display.
        lcd.print("A: Ponto Zero");
  // Opção A: Ponto Zero.
        lcd.setCursor(0, 1); // Move o cursor.
        lcd.print("B: Definicoes RF"); // Opção B: Definicoes RF.
  unsigned long tStart = millis(); // Inicia o timer.
        while (millis() - tStart < 3000) { // Espera por 3 segundos.
  char tecla = getKey(); // Lê a tecla.
            if (tecla != '\0') { // Se uma tecla foi pressionada:
                if (tecla == '#') return;
  // Volta para o menu principal se '#' for pressionado.
                processarTeclaMenuConfiguracoes(tecla); // Processa a tecla.
                break;
  // Sai do loop de espera.
            }
            if (millis() - ultimaVerificacaoTemp >= intervaloVerificacaoTemp) { // Verifica a temperatura.
  verificarTemperatura();
            }
            delay(100); // Pequeno atraso.
  }
        delay(200); // Pequeno atraso.

        lcd.clear(); // Limpa o display.
        lcd.print("C: Contagem SCAN");
  // Opção C: Contagem SCAN.
        lcd.setCursor(0, 1); // Move o cursor.
        lcd.print("D: Mais Opcoes"); // Opção D: Mais Opções.
  tStart = millis(); // Reinicia o timer.
        while (millis() - tStart < 3000) { // Espera por 3 segundos.
  char tecla = getKey(); // Lê a tecla.
            if (tecla != '\0') { // Se uma tecla foi pressionada:
                if (tecla == '#') return;
  // Volta para o menu principal se '#' for pressionado.
                processarTeclaMenuConfiguracoes(tecla); // Processa a tecla.
                break;
  // Sai do loop de espera.
            }
            if (millis() - ultimaVerificacaoTemp >= intervaloVerificacaoTemp) { // Verifica a temperatura.
  verificarTemperatura();
            }
            delay(100); // Pequeno atraso.
  }
        delay(200); // Pequeno atraso.
  }
}

void processarTeclaMenuConfiguracoes(char tecla) { // Função para processar a tecla pressionada no menu de configurações.
  switch (tecla) { // Usa switch para diferentes teclas.
        case 'A': definirPontoZero(); break; // Se 'A', chama `definirPontoZero()`.
  case 'B': mostrarMenuDadosRF(); break; // Se 'B', chama `mostrarMenuDadosRF()`.
        case 'C': mostrarMenuContScan(); break; // Se 'C', chama `mostrarMenuContScan()`.
  case 'D': mostrarMenuMaisOpcoes(); break; // Se 'D', chama `mostrarMenuMaisOpcoes()`.
        default: break; // Para outras teclas, não faz nada.
  }
}

// --- Terceiro Menu: Mais Opções ---
void mostrarMenuMaisOpcoes() { // Função para exibir e gerenciar o menu de mais opções.
  while (true) { // Loop infinito.
        lcd.clear(); // Limpa o display.
        lcd.print("A: Temperatura"); // Opção A: Status da Temperatura.
  lcd.setCursor(0, 1); // Move o cursor.
        lcd.print("B: Status WiFi"); // Opção B: Status do WiFi.
        unsigned long tStart = millis();
  // Inicia o timer.
        while (millis() - tStart < 3000) { // Espera por 3 segundos.
            char tecla = getKey();
  // Lê a tecla.
            if (tecla != '\0') { // Se uma tecla foi pressionada:
                if (tecla == '#') return;
  // Volta para o menu de configurações se '#' for pressionado.
                processarTeclaMenuMaisOpcoes(tecla); // Processa a tecla.
                break;
  // Sai do loop de espera.
            }
            if (millis() - ultimaVerificacaoTemp >= intervaloVerificacaoTemp) { // Verifica a temperatura.
  verificarTemperatura();
            }
            delay(100); // Pequeno atraso.
  }
        delay(200); // Pequeno atraso.

        lcd.clear(); // Limpa o display.
        lcd.print("C: Buzzer");
  // Opção C: Controle do Buzzer.
        lcd.setCursor(0, 1); // Move o cursor.
        lcd.print(""); // Linha vazia.
        tStart = millis();
  // Reinicia o timer.
        while (millis() - tStart < 3000) { // Espera por 3 segundos.
            char tecla = getKey();
  // Lê a tecla.
            if (tecla != '\0') { // Se uma tecla foi pressionada:
                if (tecla == '#') return;
  // Volta para o menu de configurações se '#' for pressionado.
                processarTeclaMenuMaisOpcoes(tecla); // Processa a tecla.
                break;
  // Sai do loop de espera.
            }
            if (millis() - ultimaVerificacaoTemp >= intervaloVerificacaoTemp) { // Verifica a temperatura.
  verificarTemperatura();
            }
            delay(100); // Pequeno atraso.
  }
        delay(200); // Pequeno atraso.
  }
}

void processarTeclaMenuMaisOpcoes(char tecla) { // Função para processar a tecla pressionada no menu de mais opções.
  switch (tecla) { // Usa switch para diferentes teclas.
        case 'A': mostrarStatusTemperatura(); break; // Se 'A', chama `mostrarStatusTemperatura()`.
  case 'B': mostrarStatusWifi(); break; // Se 'B', chama `mostrarStatusWifi()`.
        case 'C': mostrarMenuBuzzer(); break; // Se 'C', chama `mostrarMenuBuzzer()`.
        default: break;
  // Para outras teclas, não faz nada.
    }
}

// --- Menu definicoes RF ---
void mostrarMenuDadosRF() { // Função para exibir e gerenciar o menu de definicoes RF.
  while (true) { // Loop infinito.
        lcd.clear(); // Limpa o display.
        lcd.print("A: Status Pot."); // Opção A: Status potencia RF.
  lcd.setCursor(0, 1); // Move o cursor.
        lcd.print("B: Limiar Pot."); // Opção B: Definir limiar RF.
        unsigned long tStart = millis();
  // Inicia o timer.
        while (millis() - tStart < 3000) { // Espera por 3 segundos.
            char tecla = getKey();
  // Lê a tecla.
            if (tecla != '\0') { // Se uma tecla foi pressionada:
                if (tecla == '#') return;
  // Volta para o menu de configurações se '#' for pressionado.
                processarTeclaMenuDadosRF(tecla); // Processa a tecla.
                break;
  // Sai do loop de espera.
            }
            if (millis() - ultimaVerificacaoTemp >= intervaloVerificacaoTemp) { // Verifica a temperatura.
  verificarTemperatura();
            }
            delay(100); // Pequeno atraso.
  }
        delay(200); // Pequeno atraso.
  }
}

void processarTeclaMenuDadosRF(char tecla) { // Função para processar a tecla pressionada no menu de dados RF.
  switch (tecla) { // Usa switch para diferentes teclas.
        case 'A': mostrarStatusRF(); break; // Se 'A', chama `mostrarStatusRF()`.
  case 'B': definirFiltroRF(); break; // Se 'B', chama `definirFiltroRF()`.
        default: break; // Para outras teclas, não faz nada.
  }
}

// --- Status RF ---
void mostrarStatusRF() { // Função para exibir o status do sensor RF e permitir controle manual do motor.
  lcd.clear(); // Limpa o display.
    lcd.print("-Status Pot. RF-"); // Exibe o título.
    digitalWrite(MOTOR_EN_PIN, LOW);
  // Garante que o motor esteja habilitado para controle manual.
    delay(50); // Pequeno atraso.
    const int MAX_SPEED_DELAY = 5;
  // Velocidade máxima possível (menor delay).
    while (true) { // Loop infinito para exibir o status e controlar o motor.
  int potenciaRF = analogRead(RF_SENSOR_PIN); // Lê o valor bruto do sensor RF.
        float anguloAtualRelativo = converterParaAnguloRelativo(getAnguloFiltrado());
  // Obtém o ângulo atual filtrado e relativo.

        lcd.setCursor(0, 0); // Move o cursor.
  lcd.print("Pot. RF: " + String(potenciaRF) + "       "); // Exibe o valor do RF.
  lcd.setCursor(0, 1); // Move o cursor.
        lcd.print("Angulo: " + String(anguloAtualRelativo, 1) + "      ");
  // Exibe o ângulo.

        char tecla = getRawKey(); // Usa `getRawKey` para controle contínuo do motor (sem debounce).
  if (tecla == 'A') { // Se 'A' for pressionado:
            moverMotorPasso(true, MAX_SPEED_DELAY);
  // Roda no sentido horário na velocidade máxima.
        } else if (tecla == 'B') { // Se 'B' for pressionado:
            moverMotorPasso(false, MAX_SPEED_DELAY);
  // Roda no sentido anti-horário na velocidade máxima.
        } else if (tecla == '*' || tecla == '#') { // Se '*' (confirmar) ou '#' (cancelar) for pressionado:
            break;
  // Sai do loop.
        }
        delay(10); // Pequeno delay para evitar loop ocupado.
  }
    digitalWrite(MOTOR_EN_PIN, HIGH); // Desabilita o motor após o controle manual.
    delay(50); // Adiciona um pequeno atraso.
}

// --- Definir Limiar RF ---
void definirFiltroRF() { // Função para permitir ao usuário definir o valor limiar da potencia RF.
  lcd.clear(); // Limpa o display.
    lcd.print("Limiar Atual:"); // Exibe o título.
    lcd.setCursor(0, 1); // Move o cursor.
    lcd.print(String(rfFilterValue, 1));
  // Exibe o valor atual da limiar.
    delay(2000); // Dá tempo para o usuário ler.
  String entrada = entradaDadosLCD("Nova Limiar Pot:", true, false); // Nova solicitação de entrada.
  if (entrada == "") { // Usuário pressionou # para cancelar.
        return; // Retorna.
  }
    float novoFiltro = entrada.toFloat(); // Converte a entrada para float.
  if (novoFiltro < 0) { // Valida se o valor é negativo.
        lcd.clear(); // Limpa o display.
        lcd.print("!Valor invalido!");
  // Mensagem de erro.
        delay(1000); // Pequeno atraso.
        return; // Retorna.
    }
    rfFilterValue = novoFiltro;
  // Atualiza a variável global `rfFilterValue`.
    preferences.putFloat("rfFilter", rfFilterValue); // Salva o novo valor no NVS.
    preferences.end();
  // Confirma as mudanças na memória flash.
    preferences.begin("scanConfig", false); // Reabre para uso geral.

    lcd.clear(); // Limpa o display.
  lcd.print("-Limiar Salva!-"); // Mensagem de confirmação.
    lcd.setCursor(0, 1); // Move o cursor.
    lcd.print("Pot: " + String(rfFilterValue, 1));
  // Exibe o valor salvo.
    delay(1500); // Pequeno atraso.
}

// --- Contagem SCAN ---
void mostrarMenuContScan() { // Função para exibir a contagem de scans e permitir zerá-la.
  while (true) { // Loop infinito.
        lcd.clear(); // Limpa o display.
        lcd.print("Cont. Atual: " + String(scanNumeroAtual));
  // Exibe o número do scan atual.
        lcd.setCursor(0, 1); // Move o cursor.
        lcd.print("Zerar Contagem?");
  // Pergunta se deseja zerar a contagem.
        char tecla = getKey(); // Captura a primeira tecla.
  if (tecla == '*') { // Se '*' (Sim) for pressionado:
            lcd.clear();
  // Limpa o display.
            lcd.print("Confirmar Reset?"); // Pede confirmação.
            lcd.setCursor(0, 1); // Move o cursor.
            lcd.print("(*=Sim)  (#=Nao)");
  // Opção de não.
            playConfirmationSound(); // Feedback de áudio para a solicitação de confirmação.
  // Loop para capturar uma NOVA tecla de confirmação com timeout
            char confirmTecla = '\0';
  // Variável para a tecla de confirmação.
            unsigned long confirmStartTime = millis(); // Inicia o timer de confirmação.
  const unsigned long confirmTimeout = 5000; // 5 segundos para confirmar.
  while (confirmTecla == '\0' && (millis() - confirmStartTime < confirmTimeout)) { // Espera por uma nova tecla ou timeout.
  confirmTecla = getKey(); // Espera por uma nova tecla.
                delay(50); // Pequeno atraso.
  }

            if (confirmTecla == '*') { // Se '*' for pressionado novamente (confirmação):
                scanNumeroAtual = 0;
  // Zera a contagem de scans.
                preferences.putInt("scanNumero", scanNumeroAtual); // Salva o valor zerado no NVS.
                preferences.end();
  // Fecha a instância de preferências.
                preferences.begin("scanConfig", false); // Reabre a NVS para uso geral.
                playConfirmationSound();
  // Som de confirmação da ação.
                lcd.clear(); // Limpa o display.
                lcd.print("Contagem zerada!"); // Mensagem de confirmação.
                delay(1500);
  // Pequeno atraso.
                return; // Sai deste menu.
            } else if (confirmTecla == '#') { // Se '#' for pressionado (cancelamento):
                lcd.clear();
  // Limpa o display.
                lcd.print("---Cancelado!---"); // Feedback para cancelamento.
                delay(1000); // Pequeno atraso.
  } else { // Timeout ou tecla inválida.
                lcd.clear(); // Limpa o display.
                lcd.print("!Tempo esgotado!"); // Mensagem de timeout.
                delay(1000);
  // Pequeno atraso.
            }
        } else if (tecla == '#') { // Se '#' for pressionado (sem confirmação):
            return;
  // Volta para o menu de configurações.
        }
        delay(70); // Pequeno atraso.
  }
}

// --- Status Temperatura ---
void mostrarStatusTemperatura() { // Função para exibir o status da temperatura e do cooler.
  unsigned long lastDisplayUpdateTime = 0; // Variável para controlar o tempo da última atualização do display.
  const unsigned long displayUpdateInterval = 500; // Define o intervalo de atualização do display para 0,5 segundo.
  while (true) { // Loop infinito.
        char tecla = getKey(); // Verifica a tecla a cada Repetição do loop.
  if (tecla == '#') { // Se '#' for pressionado:
            return;
  // Volta para o menu +Opções imediatamente.
        }

        // Verifica se é hora de atualizar o display
        if (millis() - lastDisplayUpdateTime >= displayUpdateInterval) { // Se o intervalo de atualização passou:
            verificarTemperatura();
  // Garante que a temperatura seja atualizada.
            lcd.clear(); // Limpa o display.
            lcd.print("Temperatura: " + String(temperaturaAtual, 1) + " C");
  // Exibe a temperatura atual.
            lcd.setCursor(0, 1); // Move o cursor.
  // Lógica do cooler é invertida: LOW significa LIGADO, HIGH significa DESLIGADO
            lcd.print("Cooler: " + String(digitalRead(COOLER_PIN) == LOW ? "Ligado" : "Desl."));
  // Exibe o status do cooler.
            lastDisplayUpdateTime = millis(); // Reseta o timer da última atualização do display.
  }
        delay(50); // Pequeno atraso para evitar loop ocupado e permitir outras tarefas.
  }
}

// --- Menu Buzzer ---
void mostrarMenuBuzzer() { // Função para controlar o estado do buzzer (mutar/desmutar).
  while (true) { // Loop infinito.
        lcd.clear(); // Limpa o display.
        lcd.print("Buzzer: " + String(buzzerMuted ? "Mutado" : "Ligado"));
  // Exibe o estado atual do buzzer.
        lcd.setCursor(0, 1); // Move o cursor.
        lcd.print("*=Mutar #=Voltar");
  // Pergunta se deseja alternar o estado.
        char tecla = getKey(); // Lê a tecla.
  if (tecla == '*') { // Se '*' (Sim) for pressionado:
            buzzerMuted = !buzzerMuted;
  // Inverte o estado do buzzer.
            preferences.putBool("buzzerMuted", buzzerMuted); // Salva o novo estado no NVS.
            preferences.end(); // Confirma as mudanças.
  preferences.begin("scanConfig", false); // Reabre para uso geral.
            playMuteToggleSound(); // Toca o som de alternância.
            lcd.clear(); // Limpa o display.
  lcd.print("Buzzer " + String(buzzerMuted ? "Mutado!" : "Ligado!")); // Mensagem de confirmação.
            delay(1500); // Pequeno atraso.
  } else if (tecla == '#') { // Se '#' (Não) for pressionado:
            return;
  // Volta para o menu +Opções.
        }
        delay(70); // Pequeno atraso.
  }
}

// --------------- Setup ---------------
void setup() { // Função de configuração inicial, executada uma vez ao ligar ou reiniciar o ESP32.
  Serial.begin(115200); // Inicia a comunicação serial com o computador a 115200 bauds para depuração.
Wire.begin();
  // Inicia a comunicação I2C (Wire library).
lcd.init(); // Inicializa o display LCD.
lcd.backlight();
  // Liga a luz de fundo do LCD.

pinMode(BUZZER_PIN, OUTPUT); // Configura o pino do buzzer como saída.

lcd.clear();
  // Limpa o display.
lcd.setCursor(2, 0); // Move o cursor para a posição (3, 0).
lcd.print("MDPRA IFSC");
  // Exibe o título.
lcd.setCursor(2, 1); // Move o cursor para a posição (2, 1).
lcd.print("Bem-vindo!");
  // Exibe a mensagem de boas-vindas.
delay(1600); // Pequeno atraso para o usuário ler a mensagem.

pinMode(MOTOR_EN_PIN, OUTPUT);
  // Configura o pino de habilitação do motor como saída.
pinMode(MOTOR_STEP_PIN, OUTPUT);
  // Configura o pino de passo do motor como saída.
pinMode(MOTOR_DIR_PIN, OUTPUT);
  // Configura o pino de direção do motor como saída.
pinMode(COOLER_PIN, OUTPUT); // Configura o pino do cooler como saída.
  digitalWrite(MOTOR_EN_PIN, LOW); // Garante que o motor esteja habilitado no início (LOW = habilitado).
delay(50);
  // Pequeno atraso para o driver do motor inicializar.

if (!checkPCF()) { // Verifica a comunicação com o PCF8574 (teclado).
  // Se falhar:
lcd.clear(); // Limpa o display.
lcd.print("!!Erro Teclado!!"); // Exibe mensagem de erro.
lcd.setCursor(0, 1); // Move o cursor.
  lcd.print("!Nao Detectado!"); // Mensagem de não detectado.
delay(1800); // Pequeno atraso.
while (true);
  // Entra em um loop infinito, travando o programa, pois o teclado é essencial.
} else {
writePCF(0xFF);
  // Se o PCF8574 estiver OK, escreve 0xFF para desativar todas as linhas do teclado.
  }

if (!inicializarSD()) { // Tenta inicializar o cartão SD. Se falhar:
while (true);
  // Entra em um loop infinito, travando o programa, pois o SD é essencial.
}

sensors.begin();
  // Inicializa a comunicação com os sensores de temperatura Dallas.
  if (!as5600Begin()) { // Tenta inicializar o sensor de ângulo AS5600. Se falhar:
lcd.clear(); // Limpa o display.
lcd.print("!!Erro AS5600!!");
  // Exibe mensagem de erro.
lcd.setCursor(0, 1); // Move o cursor.
lcd.print("!Nao Detectado!"); // Mensagem de não detectado.
delay(1800);
  // Pequeno atraso.
while(true); // Entra em um loop infinito, travando o programa, pois o sensor de ângulo é essencial.
  }

preferences.begin("scanConfig", false); // Inicia a instância de preferências para o namespace "scanConfig" em modo de leitura/escrita.

anguloTotal = preferences.getFloat("anguloTotal", 180.0);
  // Carrega `anguloTotal` do NVS, com 180.0 como padrão.
anguloPasso = preferences.getFloat("anguloPasso", 5.0);
  // Carrega `anguloPasso` do NVS, com 5.0 como padrão.
leiturasPA = preferences.getInt("leiturasPA", 1);
  // Carrega `leiturasPA` do NVS, com 1 como padrão.
zeroPonto = preferences.getFloat("zeroPonto", 0.0);
  // Carrega `zeroPonto` do NVS, com 0.0 como padrão.
scanNumeroAtual = preferences.getInt("scanNumero", 0);
  // Carrega `scanNumeroAtual` do NVS, com 0 como padrão.
rfFilterValue = preferences.getFloat("rfFilter", 0.0);
  // Carrega o filtro RF do NVS, com 0.0 como padrão.
buzzerMuted = preferences.getBool("buzzerMuted", false);
  // Carrega o estado do buzzer do NVS, com false como padrão.
// Carrega a última data salva do NVS.
  // Se não houver, usa os valores padrão.
diaAtual = preferences.getInt("diaAtual", 11);
mesAtual = preferences.getInt("mesAtual", 9);
anoAtual = preferences.getInt("anoAtual", 2025);
  Serial.println("NVS: Setup: Configuracoes iniciais carregadas."); // Mensagem de depuração.
Serial.println("NVS: Setup: anguloTotal: " + String(anguloTotal)); // Exibe `anguloTotal`.
  Serial.println("NVS: Setup: anguloPasso: " + String(anguloPasso)); // Exibe `anguloPasso`.
Serial.println("NVS: Setup: leiturasPA: " + String(leiturasPA)); // Exibe `leiturasPA`.
  Serial.println("NVS: Setup: zeroPonto: " + String(zeroPonto)); // Exibe `zeroPonto`.
Serial.println("NVS: Setup: scanNumeroAtual: " + String(scanNumeroAtual)); // Exibe `scanNumeroAtual`.
  Serial.println("NVS: Setup: rfFilterValue: " + String(rfFilterValue)); // Exibe `rfFilterValue`.
Serial.println("NVS: Setup: buzzerMuted: " + String(buzzerMuted)); // Exibe `buzzerMuted`.
  Serial.println("NVS: Setup: Data inicial (carregada ou padrao): " + String(diaAtual) + "/" + String(mesAtual) + "/" + String(anoAtual)); // DEBUG.
  
  // --- ALTERADO: Inicialização do novo filtro de ângulo ---
  // Faz uma leitura inicial para que o filtro tenha um ponto de partida.
  getAnguloFiltrado(); 

lcd.clear(); // Limpa o display.
lcd.print("WiFi Conectando!");
  // Mensagem de conexão Wi-Fi.
lcd.setCursor(0, 1); // Move o cursor.
lcd.print(WIFI_SSID); // Exibe o SSID da rede.
WiFi.begin(WIFI_SSID, WIFI_PASS);
  // Tenta conectar ao Wi-Fi com o SSID e senha definidos.

unsigned long startTime = millis();
  // Inicia o timer para o timeout da conexão Wi-Fi.
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 20000) { // Loop enquanto não conecta ou o timeout de 20 segundos não expira.
  delay(500); // Pequeno atraso.
lcd.print("."); // Exibe um ponto no LCD para indicar progresso.
  }
if (WiFi.status() == WL_CONNECTED) { // Se a conexão Wi-Fi foi bem-sucedida:
    configTime(-10800, 0, "pool.ntp.org", "time.nist.gov");
  // Configura o NTP para obter a hora, definindo o fuso horário para UTC-3 (-10800 segundos).
  // Força uma atualização imediata da data via NTP e salva no NVS ao conectar ao Wi-Fi.
    struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
        diaAtual = timeinfo.tm_mday;
        mesAtual = timeinfo.tm_mon + 1;
  anoAtual = timeinfo.tm_year + 1900;
        preferences.putInt("diaAtual", diaAtual);
        preferences.putInt("mesAtual", mesAtual);
        preferences.putInt("anoAtual", anoAtual);
  Serial.println("NVS: Data atualizada e salva via NTP no setup: " + String(diaAtual) + "/" + String(mesAtual) + "/" + String(anoAtual));
  // DEBUG.
    } else {
        Serial.println("NTP: Falha ao obter hora no setup, usando data carregada/padrao.");
  // DEBUG.
    }

    lcd.clear(); // Limpa o display.
    lcd.print("!WiFi Conectado!"); // Mensagem de sucesso.
    lcd.setCursor(0, 1);
  // Move o cursor.
    lcd.print(WiFi.localIP()); // Exibe o endereço IP local do ESP32.
    delay(1500); // Pequeno atraso.
    wifiConectado = true;
  // Define o flag `wifiConectado` como verdadeiro.
    Serial.println("WiFi: Conectado com IP: " + WiFi.localIP().toString()); // Mensagem de depuração.
  } else { // Se a conexão Wi-Fi falhou:
lcd.clear(); // Limpa o display.
lcd.print("!!WiFi Falhou!!"); // Mensagem de falha.
  lcd.setCursor(0, 1); // Move o cursor.
lcd.print("!!Desconectado!!"); // Mensagem de desconectado.
delay(1500); // Pequeno atraso.
wifiConectado = false;
  // Define o flag `wifiConectado` como falso.
Serial.println("WiFi: Falha na conexão!"); // Mensagem de depuração.
}

mostrarMenuPrincipal();
  // Chama a função para exibir o menu principal após a inicialização.
}

void loop() { // Função principal do programa, executada repetidamente após o `setup()`.
  if (millis() - ultimaVerificacaoTemp >= intervaloVerificacaoTemp) { // Verifica se é hora de verificar a temperatura.
  verificarTemperatura();
  // Chama a função de verificação de temperatura.
}
atualizarDataSimulada(); // Atualiza a data simulada (ou via NTP se disponível).
  if (scanAtivo) { // Se um scan estiver ativo:
  executarScan(); // Chama a função para executar o scan.
  } else { // Se nenhum scan estiver ativo:
  mostrarMenuPrincipal();
  // Garante que o menu principal seja exibido quando não há scan ativo.
}
delay(10);
  // Pequeno atraso para evitar loop ocupado e permitir outras tarefas.
}