# BoardCheck

Testa se um modelo de IA roda em uma placa que você não tem em mãos. Escolha a placa, abra o modelo
e clique em **Testar**: o BoardCheck diz se cabe na memória, se a placa roda todas as operações e
quanto tempo deve levar.

![Demonstração do BoardCheck](docs/demo.gif)

[Ver em vídeo, com mais definição](docs/demo.mp4)

- [Como usar](#como-usar)
- [Como conseguir o arquivo do modelo](#como-conseguir-o-arquivo-do-modelo)
- [Como conseguir a config da placa](#como-conseguir-a-config-da-placa)
- [Como funciona](#como-funciona)
- [O que já foi conferido](#o-que-já-foi-conferido)
- [Compilar](#compilar)
- [Código](#código)

## Como usar

1. [Compile o programa](#compilar) e abra `boardcheck`, que fica em `build/bin`. Ainda não há um
   pacote pronto em **Releases**.
2. Escolha a placa na lista.
3. Clique em **Modelo** e abra o arquivo, ou arraste-o para a janela.
4. Clique em **Testar**.

| Placas que já vêm no programa | Modelo | O que você recebe |
|---|---|---|
| Raspberry Pi 3 B+, 4, 5 e Zero 2 W | `.onnx` | Memória RAM, tempo por imagem e, com o Docker, execução no processador emulado |
| ESP32, ESP32-S3, STM32F446RE, F746ZG e F767ZI | `.tflite` | Flash, RAM, operações aceitas e tempo. Energia nos dois primeiros STM32 |

O resultado aparece em abas:

| Aba | Mostra |
|---|---|
| **Teste** | O veredito e o motivo de cada item |
| **Placa** | O que a config diz da placa e de onde vieram as medições |
| **Camadas** | Cada operação do modelo, com contas, memória e, em placa calibrada, tempo |
| **Memória** | Quanto o modelo ocupa e em qual camada está o pico |
| **Velocidade** | A faixa de tempo prevista e onde está o trabalho |

**Emular o processador** é opcional. Precisa do Docker Desktop aberto e, na primeira vez, de
internet. **Relatório** salva tudo em um arquivo de texto.

## Como conseguir o arquivo do modelo

### `.onnx`, para Raspberry Pi

Da Ultralytics (YOLO):

```bash
yolo export model=modelo.pt format=onnx
```

Do PyTorch, com `pip install onnx onnxscript`:

```python
exemplo = torch.zeros(1, 3, 224, 224)  # O tamanho de imagem que o seu modelo usa.
torch.onnx.export(modelo.eval(), exemplo, "modelo.onnx", external_data=False)
```

### `.tflite`, para ESP32 e STM32

O modelo precisa estar em int8, que é o formato em que os tempos das placas foram medidos. Do Keras:

```python
def exemplos():
    for imagem in imagens_de_treino[:100]:
        yield [imagem[None].astype("float32")]

conversor = tf.lite.TFLiteConverter.from_keras_model(modelo)
conversor.optimizations = [tf.lite.Optimize.DEFAULT]
conversor.representative_dataset = exemplos
conversor.target_spec.supported_ops = [tf.lite.OpsSet.TFLITE_BUILTINS_INT8]
conversor.inference_input_type = tf.int8
conversor.inference_output_type = tf.int8
open("modelo.tflite", "wb").write(conversor.convert())
```

Para experimentar sem ter um modelo, use `tests/models/micro_speech_quantized.tflite`, que está
neste repositório.

## Como conseguir a config da placa

A config é um arquivo `.yaml` que descreve a placa. As que já vêm no programa estão na pasta
[`boards`](boards), com a origem dos valores. Para outra placa, há três caminhos:

| Você tem | Caminho | Resultado |
|---|---|---|
| A placa em mãos, com Linux ARM de 64 bits | [Medir na placa](#1-medir-na-placa) | Previsão por operação, a melhor |
| Só a ficha técnica | [Botão Nova](#2-criar-pela-janela) | Tudo, menos o tempo |
| A ficha técnica e o tempo de algum modelo nela | [Escrever o arquivo](#3-escrever-o-arquivo) | Tudo, com uma faixa de tempo larga |

Com o arquivo pronto, clique em **Importar** ou arraste-o para a janela. A placa entra na lista e
continua lá nas próximas vezes. Para tirar, use **Placa > Remover**.

### 1. Medir na placa

O programa `boardcheck-calibrate`, da pasta `arm64` do pacote, roda na placa e escreve a config.
Troque `pi@raspberrypi.local` pelo endereço da sua:

```bash
# No PC: copia a pasta arm64 para a placa.
scp -r arm64 pi@raspberrypi.local:boardcheck

# Na placa: mede e grava raspberry-pi-4-4-gb.yaml.
ssh pi@raspberrypi.local
cd boardcheck
chmod +x boardcheck-calibrate
./boardcheck-calibrate "Raspberry Pi 4 (4 GB)"
exit

# No PC: traz o arquivo, para importar no BoardCheck.
scp pi@raspberrypi.local:boardcheck/raspberry-pi-4-4-gb.yaml .
```

Enquanto o pacote não sai, [compile](#compilar) na própria placa, com
`-DBOARDCHECK_GUI=OFF -DBOARDCHECK_MICRO=OFF` no lugar de `-DBOARDCHECK_TESTS=ON`. O programa fica em
`build/bin`.

Feche os outros programas da placa antes. Levou 70 segundos em um PC; na placa deve demorar mais.
Precisa da glibc 2.34 ou mais nova (Raspberry Pi OS Bookworm em diante).

Para comparar a previsão com o tempo real dos seus modelos, rode na placa:

```bash
./boardcheck-calibrate --check raspberry-pi-4-4-gb.yaml modelo.onnx
```

### 2. Criar pela janela

Clique em **Nova** e preencha os campos. A tabela do próximo item diz onde achar cada valor.

### 3. Escrever o arquivo

Copie o arquivo mais parecido da pasta `boards` e troque os valores.

Placa com Linux:

```yaml
kind: linux
name: Raspberry Pi 4
cpu: cortex-a72
ram_options_mb: [1024, 2048, 4096, 8192]
system_reserved_mb: 512
speed:
  method: references
  source: De onde vieram os tempos.
  margin: 1.2
  references:
    - {model: ResNet18, million_macs: 1814, milliseconds: 166}
```

Microcontrolador:

```yaml
kind: microcontroller
name: Minha placa
flash_kb: 1024
firmware_flash_kb: 128
ram_kb: 320
firmware_ram_kb: 8
external_ram_kb: 0          # Opcional.
accelerator_scratch_kb: 0   # Opcional.
active_power_mw: 442        # Opcional.
# O bloco speed também é opcional, e é igual ao do exemplo anterior.
```

| Campo | Onde achar |
|---|---|
| `cpu` | Comando `lscpu` na placa. Aceita `cortex-a35`, `a53`, `a55`, `a57`, `a72`, `a76` e `neoverse-n1` |
| `ram_options_mb` | Ficha técnica: as versões de RAM em que a placa é vendida |
| `system_reserved_mb` | Comando `free -m` na placa: `total` menos `available`, com o seu programa aberto |
| `flash_kb`, `ram_kb` | Ficha técnica do chip |
| `firmware_flash_kb`, `firmware_ram_kb` | O tamanho que o compilador mostra no fim da compilação do seu programa, sem o modelo |
| `external_ram_kb` | Ficha técnica do módulo, se ele tiver PSRAM |
| `accelerator_scratch_kb` | Documentação da biblioteca do fabricante, como a ESP-NN |
| `active_power_mw` | Potência medida com o modelo rodando. Sem ela, não há previsão de energia |
| `million_macs` | O campo **Contas** da aba **Camadas**, depois de testar o modelo em qualquer placa |
| `milliseconds` | O tempo desse modelo na placa, medido por você ou publicado |
| `margin` | Folga da faixa quando há poucas referências: 1.2 se elas forem variadas, 2.0 se for uma só |

Se um campo faltar ou estiver errado, o BoardCheck diz qual é. Mediu uma placa? Envie o `.yaml` em um
pull request: é a contribuição que mais ajuda o projeto.

## Como funciona

![Método do BoardCheck, em cinco partes](docs/metodo.png)

**a**, O modelo e a config da placa entram. **b**, O modelo roda no PC com a mesma biblioteca da
placa: as camadas são lidas depois da fusão e a memória é medida. Com o Docker, ele roda também no
processador emulado, e as respostas são comparadas. **c**, O tempo previsto é um custo fixo mais a
soma das operações, e sai como uma faixa. **d**, O veredito é o pior item. **e**, A calibração mede a
placa uma vez e produz a config. Os gráficos usam medições reais, feitas em um PC: a memória é do
`person_detect`, os tempos em **c** são da MobileNetV2 e os pontos em **e** são de uma calibração
completa.

| Decisão | Fonte |
|---|---|
| Tempo total = custo fixo + soma do tempo previsto de cada operação, com regressão Lasso de pesos não negativos | [Li, Paolieri e Golubchik, 2024](https://doi.org/10.1016/j.peva.2024.102429) |
| Prever depois de a biblioteca fundir as camadas, e não pelo desenho original da rede | [Zhang et al., 2021 (nn-Meter)](https://doi.org/10.1145/3458864.3467882) |
| Faixa de tempo tirada dos erros em redes que ficaram fora do ajuste | [Angelopoulos e Bates, 2023](https://doi.org/10.1561/2200000101) |
| Em microcontroladores, tempo proporcional às contas e energia proporcional ao tempo | [Banbury et al., 2021 (MicroNets)](https://arxiv.org/abs/2010.11267) |
| Memória de microcontrolador medida na própria biblioteca, separada em fixa e reaproveitada | [David et al., 2021 (TensorFlow Lite Micro)](https://arxiv.org/abs/2010.08678) |
| Repetir a medição e usar a mediana | [Banbury et al., 2021 (MLPerf Tiny)](https://arxiv.org/abs/2106.07597) |

### Quanto confiar em cada resposta

| Item | Como é obtido | Confiança |
|---|---|---|
| Memória | Medida no PC, com a mesma biblioteca da placa | Alta no microcontrolador e boa no Raspberry. O espaço do sistema e do seu programa é uma suposição que você ajusta na config |
| Operações aceitas | O modelo é carregado pela biblioteca da placa. No Raspberry, a emulação confere também as instruções do processador | Alta |
| Tempo | Previsão. O PC não tem como medir a velocidade de outra placa | Uma faixa, não um número exato |
| Energia | Potência medida da placa vezes o tempo previsto | Herda o erro do tempo |

- As placas que já vêm no programa não foram calibradas: usam tempos publicados por terceiros e uma
  conta só pelo número de operações. Por isso as faixas são largas.
- A garantia da faixa vale para redes parecidas com as da calibração. Uma arquitetura muito
  diferente pode ficar fora dela.
- O BoardCheck não mede a acurácia (as entradas são sorteadas) e não considera GPU, NPU, aquecimento
  nem outros programas abertos na placa.

## O que já foi conferido

| O que foi comparado | Resultado |
|---|---|
| RAM do `person_detect` na sonda de 32 bits × valor do artigo do TensorFlow Lite Micro | 82,25 KB × 81,79 KB |
| RAM de 9 modelos `.onnx`: conta do programa de Windows (no Wine) × ARM64 emulado | Entre 0,97 e 1,13 vezes. No PC com Linux, entre 1,17 e 1,55 vezes, ou seja, com sobra |
| Tempo do `person_detect` no STM32F746ZG × valor publicado, que não entrou na config | 100 ms, faixa de 44 a 227 ms × 108 ms |
| Calibração por operação × tempo medido, 10 redes conhecidas em 3 rodadas | 29 de 30 dentro da faixa, erro médio de 14,7% |
| O mesmo em um Cortex-A72 emulado, 7 redes em 1 rodada | 7 de 7 dentro da faixa, erro médio de 21% |

As duas últimas linhas vêm de um PC x86 compartilhado e de um emulador, não de uma placa ARM: elas
mostram que o método funciona, não o erro no seu Raspberry. A rede que ficou fora foi a ViT-B/16, em
uma rodada em que ela levou quase o dobro do tempo das outras duas.

**Ainda falta conferir em placa física.** Compilado em um Windows 11, o programa passou nos testes e
rodou modelos `.tflite` e `.onnx`, este também no processador emulado. O pacote do Windows, que é
gerado no Linux, só foi testado no Wine, e a sonda de 32 bits dele (`boardcheck-micro32.exe`), na
versão de Linux. Se ela não abrir, o BoardCheck usa a de 64 bits, que conta um pouco mais de
memória.

## Compilar

Você precisa do Git, do CMake 3.24 ou mais novo, do Ninja e de um compilador C++20:

- **No Linux**, instale também os cabeçalhos do X11 (`libx11-dev libxft-dev libxinerama-dev
  libxcursor-dev libxrender-dev libxfixes-dev`).
- **No Windows**, `winget install BrechtSanders.WinLibs.POSIX.UCRT` traz o compilador, o CMake e o
  Ninja. Abra o terminal de novo depois de instalar.

```bash
git clone https://github.com/ariwired/BoardCheck.git
cd BoardCheck
cmake -S . -B build -G Ninja -DBOARDCHECK_TESTS=ON
cmake --build build
./build/bin/boardcheck-tests
./build/bin/boardcheck
```

As bibliotecas são baixadas sozinhas, em versões fixas, e a primeira compilação leva vários minutos.
Se no Windows o download falhar com um erro de certificado SSL, acrescente ao primeiro comando os
certificados que vêm com o Git:
`-DCMAKE_TLS_CAINFO="C:/Program Files/Git/usr/ssl/certs/ca-bundle.crt"`.

Compilar assim não gera a pasta `arm64`, usada para emular o processador e para calibrar uma placa.
Para criá-la, compile em um Linux ARM de 64 bits, com `-DBOARDCHECK_GUI=OFF -DBOARDCHECK_MICRO=OFF`
no lugar de `-DBOARDCHECK_TESTS=ON`, e copie o conteúdo de `build/bin` para uma pasta `arm64` ao lado
do `boardcheck`.

O pacote do Windows, que já traz essa pasta, é gerado no Linux por `scripts/build-windows.sh`. Rode
com `--help` para ver o que ele precisa.

## Código

As docstrings (`///`, no formato do Doxygen) estão em inglês e os textos da tela, em português.
Comece por `src/core/verification.hpp`: `verify()` conta o teste inteiro em poucos passos.

| Pasta | Conteúdo |
|---|---|
| `src/core` | As regras. Não conhece a janela nem as bibliotecas de IA |
| `src/gui` | A janela, com um arquivo por aba |
| `src/probe` | `boardcheck-probe`: roda um `.onnx` e mede memória e camadas |
| `src/micro` | `boardcheck-micro`: carrega um `.tflite` com o TensorFlow Lite Micro |
| `src/calibrate` | `boardcheck-calibrate`: roda na placa e escreve a config |
| `boards` | As configs das placas |
| `tests` | Os testes |

Em `src/core`, cada arquivo cuida de um assunto:

| Arquivo | Assunto |
|---|---|
| `verification` | A ordem do teste, em placa com Linux e em microcontrolador |
| `checks` | As regras de cada veredito |
| `emulation` | Docker e QEMU |
| `helper_programs`, `process` | Abrir as sondas e ler o que elas medem |
| `board`, `model`, `report` | A config, o modelo e o resultado |
| `speed`, `statistics` | A previsão de tempo e a matemática dela |

As sondas são programas separados para que um modelo com defeito derrube a sonda, e não a janela.

## Licença

MIT. As bibliotecas usadas estão em [THIRD_PARTY.md](THIRD_PARTY.md).
