# SotC-Android — relatório geral e estado atual (01/12/2026)

Port Android (ARM64) do *Shadow of the Colossus* de PS4 (CUSA08809 / CUSA08034), baseado no
[port de PC do AjncSystem](https://github.com/AjncSystem/ShadowOfTheColossus-PC). Este relatório junta
tudo o que foi feito, medido e descartado até o fim do dia 01/12/2026. Os detalhes ficam em
[RELATORIO.md](RELATORIO.md) (diário com horários), [REGISTRO.md](REGISTRO.md) (resumo vivo) e
[MEMORIA-QUEDAS.md](MEMORIA-QUEDAS.md) (investigação dos fechamentos).

**Aparelho de todas as medições:** AYN Odin 3 (Snapdragon 8 Elite, Adreno 830, 12 GB, 10,9 GB
utilizáveis), **modo de desempenho padrão** (CPU ~2,2 GHz; o modo máximo não é usado, esquenta
demais), driver Turnip próprio embutido no APK, jogo Europa 1.01 com atualização.

---

## 1. Resumo em uma tela

| Pilar | Estado |
|---|---|
| **Instalação** | ✅ Um APK só (11,6 MB). Instalar, escolher a pasta do jogo, tocar em JOGAR. O APK prepara a imagem do jogo no próprio aparelho. Atualiza sozinho pelo launcher. |
| **Imagem** | ✅ Limpa: sem pontos coloridos, sem fachada manchada, grama e cavalo corretos. |
| **FPS** | ✅ **30 FPS no mundo aberto**; 26–27 jogando na frente do Santuário (a cena mais pesada). |
| **Interface** | ✅ Launcher e menu do jogo em 6 idiomas (pt, en, es, zh, ko, ru), controles na tela, gaveta de ajustes rápidos, visual novo com arte. |
| **Calor** | ✅ −14% de CPU com o mesmo FPS (v0.78.8). |
| **Fechamento "do nada"** | 🟡 **O último grande problema.** O Android mata o jogo por falta de RAM em sessões longas, principalmente nas trocas de área. Mais raro desde a v0.78.9; ainda sem solução definitiva. |

**Versão publicada:** [v0.78.9](https://github.com/AjncSystem/ShadowOfTheColossus-Android/releases/tag/v0.78.9) (Latest).

---

## 2. Releases publicados

| Versão | Data | O que trouxe |
|---|---|---|
| v0.77 – v0.77.1 | 25–28/11 | Primeiras versões públicas (runtime do PC 0.77) |
| v0.78 | 01/12 | Runtime do PC 0.78; FPS ~20 → ~26; pontos coloridos e fachada corrigidos; minimizar sem fechar; interface nova; "só escolher a pasta" |
| v0.78.1 | 01/12 | Launcher em português e inglês |
| v0.78.2 | 01/12 | Seis idiomas no launcher e no menu do jogo; fonte CJK do menu |
| v0.78.3 | 01/12 | ~20% mais FPS no Santuário (19,0 → ~23) |
| v0.78.4 | 01/12 | Visual novo (cartões, seções, letras grandes, rolagem); atualização automática |
| v0.78.5 | 01/12 | Jogo em português (o código 15 era norueguês); pedido de permissão de arquivos |
| v0.78.6 | 01/12 | Arte no launcher, painéis semitransparentes |
| v0.78.7 | 01/12 | Leitura direta da memória unificada: mundo aberto 30 FPS, Santuário 26–27 |
| v0.78.8 | 01/12 | −14% de CPU; opções de grama do menu aplicadas; sem modo PS4 Pro |
| **v0.78.9** | 01/12 | Vazamento de memória do PC (#219) corrigido; perfil de memória econômico; leitores de memória e motivo do fechamento; APK 18,2 → 11,6 MB |

O README da `main` foi reescrito com todo esse histórico, capturas novas (jogo a 30 FPS, menu rápido,
launcher) e a arte do título no topo.

---

## 3. FPS — o que foi feito

O limite é a **CPU da thread de desenho** (a GPU fica ~80% ocupada), não a GPU.

| Mudança | Resultado (Santuário, câmera parada) |
|---|---|
| Ponto de partida (v0.77) | ~19–20 FPS |
| Menos despertares do gravador, alvo de drenagem, envio a cada 64 desenhos | ~+3 FPS |
| Segunda fila da GPU no nosso Turnip para as cópias de leitura | ~+1,5 FPS |
| Dica de desempenho do Android (ADPF) | clocks mais estáveis |
| DrawReplay (do PC 0.78) consertado para o Adreno | menos trabalho por quadro |
| Cópias da segunda fila assíncronas | 19,0 → 22,0 |
| Trava `pthread_rwlock` nas marcas da GPU | 22,0 → 22,8 |
| **Leitura direta dos resultados da GPU** na memória unificada (267.216 cópias conferidas byte a byte) | 25,0 → **29,9** (teste); jogando: mundo aberto 30, Santuário 26–27 |
| Sem giro nas travas (`SOTC_MUTEX_SPIN_US=0`) | mesmo FPS, CPU do jogo 5,60 → 4,82 núcleos (−14%) |

**Testado e descartado (medido):** gravador acordado menos (ruído), giro do gravador (ruído), envios
menos frequentes (pior), carência de faltas maior (pior), buffers pequenos sem rastreio (sem ganho),
leituras empurradas depois do culling (sem ganho), Turnip `sysmem`/`gmem` forçados (pior), afinidade de
threads (pior), userfaultfd (indisponível no kernel 6.6), mapa de visibilidade direto (−4 FPS), port AOT
do Daedalus (12–16 FPS contra ~23 do nosso na mesma cena).

---

## 4. Imagem — defeitos corrigidos

- **Pontos coloridos nas rochas e fachada manchada:** vinham da importação das arenas; desligada.
- **Polígonos chapados piscando:** `WRITE_DATA` volta a avançar a época do fence.
- **DrawReplay quebrava a imagem no Adreno:** o teste de "mudou?" foi para o `ExecuteBackOp`.
- **Jogo em norueguês:** o código de idioma 15 é norueguês; o certo é 7 (migra sozinho).

---

## 5. Fechamento "do nada" — investigação completa

### 5.1 O que é

- **Não é erro do jogo.** É o *low memory killer* do Android matando o processo com SIGKILL
  (`min watermark is breached`). Por isso o log do jogo nunca mostrava nada.
- O Android registra o motivo como `LOW_MEMORY`. Desde a v0.78.9 o launcher mostra isso ao jogador.
- Acontece mais nas **trocas de área** (ex.: entrada da floresta) e na **torre central**, os pontos
  mais pesados do jogo.

### 5.2 Para onde vai a memória (medido no aparelho)

| Parte | Tamanho | Vai para o swap? |
|---|---|---|
| Memória do próprio jogo (o "PS4") | ~5,7 GB (3,4 na RAM + 2,3 comprimidos) | **sim** |
| Cópia dos buffers do jogo na GPU (cache) | ~2,5 GB **em uso** | **não** |
| Alocador da GPU (texturas ~0,8–1,0 GB, alvos, buffers temporários, fragmentação) | ~1,8–2,0 GB | **não** |
| O port em si (heap, FEX) | ~0,5 GB | sim |

A memória da GPU cresce de 2,8 GB (1 min) até ~5 GB, e é ela que não pode ir para o swap.

### 5.3 Ferramentas criadas para medir

- **`tools/attract_bench.sh`**: segura X para pular a intro e deixa a demonstração da tela de título
  rodar sozinha (Agro e Wander pelo mapa, mesma rota, com trocas de área). Grava memória e FPS.
- **Leitor no jogo** (`SotC-Mem`, `files/memlog.txt`): RAM, swap, memória total da GPU e memória livre,
  a cada 1–5 s. Mostra o que subiu no segundo da queda.
- **Motivo do fechamento no launcher** (`ApplicationExitInfo`).
- **`tools/stutter_ab.sh`**: conta quadros acima de 50 ms (travadas) por configuração.

### 5.4 O que foi testado

| Tentativa | Resultado |
|---|---|
| Vazamento do PC #219 corrigido (no padrão desde v0.78.9) | menos quedas (2 em 15 min → 0–1) |
| Perfil de memória econômico (no padrão desde v0.78.9) | +0,3 GB livres, mesmo FPS |
| Perfil médio | pior que o normal |
| Limpeza mais agressiva do cache | o jogo recarrega o que foi solto; o cache fica em ~2,5 GB |
| **Importação** da memória do jogo na GPU (tirar a cópia de ~2,5 GB), em 4 formas: blocos grandes, blocos pequenos, exata por arena, só leitura | Corta a memória da GPU (até 2,4 GB), mas **quebra a imagem** (pontos, grama sumindo, cavalo em pedaços) ou **trava a GPU** (device lost). O cache foi feito supondo uma cópia; tirá-la exige reescrever a sincronização. **Desligada.** |
| **Teto rígido da memória da GPU** (`SOTC_GPU_HARD_CAP_MB`) | Segura o crescimento lento da GPU |
| **Memória fria** (`SOTC_GUEST_COLD_MB`: avisa o Linux para mandar a memória parada do jogo para o swap antes do aperto) | Ajuda nos picos de carregamento |
| Teto + memória fria juntos | O jogo durou até **18 min 36 s** (antes 9–14 min), **mas causaram travadas** (linha de FPS pulsando). Foram suavizados (memória fria a cada 10 s, em pedaços; teto mais calmo) — **ainda não medidos**. Hoje estão **desligados no Odin**. |

### 5.5 O que derruba o jogo hoje

Um **salto de 0,5–0,9 GB na memória da GPU em 1 segundo**, numa troca de área. O log mostra a origem:
**buffers temporários de envio de texturas** (`staging-large 4 (512 MiB)`). Cada textura grande da área
nova (50–70 MB) pede um buffer próprio de 64–128 MB, todos no mesmo quadro. Nenhuma limpeza acompanha
um salto desses.

### 5.6 Comparação com o port do Daedalus (AOT v0.2.0)

Mesma demonstração, mesmo aparelho: o jogo dele usa memória parecida (~5,1–5,4 GB) e **caiu aos ~80 s**
com erro do próprio jogo (código 139, falha de segmentação). Ele também fecha, e mais cedo.

---

## 6. Próximos passos

1. **Medir as travadas** das proteções suavizadas (`tools/stutter_ab.sh`). Se estiverem limpas,
   ligar por padrão.
2. **Enviar texturas grandes em pedaços** por um buffer temporário pequeno e fixo, para acabar com o
   salto de 0,5–0,9 GB nas trocas de área. É o conserto com mais chance de resolver o fechamento.
3. **Confirmação de 25 min** na demonstração, passando pelas trocas de área.
4. Depois: publicar como v0.79 com notas detalhadas.
5. A longo prazo: reescrever a sincronização para a importação funcionar (tira ~1,3–2,5 GB da GPU e
   abriria espaço para aparelhos de 8 GB).

---

## 7. Estado do Odin agora

- APK de **teste** (0.78.9 + proteções no código), com as proteções **desligadas** em `extra_env`
  (`SOTC_GPU_HARD_CAP_MB=0 SOTC_GUEST_COLD_MB=0`). Sem travadas (confirmado pelo usuário).
- Jogo abre direto (pula a intro); idioma automático.
- Código no branch `fix/arena-import-crash-memoria` (commit `0338b35`), **não publicado**.
