# Cronograma de Testes — Shadow of the Colossus no Odin 3

## Objetivo
Resolver o crash por OOM (Out of Memory) que ocorre após ~24 minutos de jogo.

## Diagnóstico Atual
- **Crash a t≈1451s** (~24 min)
- Processo `:game` RSS: **3.48 GB**
- Processo GPU: **4.24 GB**
- Total: **~7.7 GB** de RAM física esgotada
- **Causa provável:** acúmulo de texturas/VRAM no driver Turnip + resolução interna alta

---

## Fase 1 — Mapeamento e Correções de Memória

### 1.1 Identificar configurações de memória
- [ ] Verificar resolução interna no código (render scale, framebuffer)
- [ ] Verificar limite de VRAM no driver Turnip custom (eviction policy, texture cache)
- [ ] Verificar flags FEX (mmap, arena size, JIT cache)
- [ ] Verificar uso de buffers de som/vídeo

### 1.2 Aplicar correções seguras
**Estratégias a testar (em ordem de menor para maior impacto visual):**

1. **Reduzir resolução interna** (scale factor 0.75 ou 0.85)
   - Impacto: leve perda de qualidade visual
   - Ganho: ~30-40% menos VRAM/GPU
   
2. **Limitar texturas/LOD** (se houver config no projeto)
   - Impacto: texturas menos nítidas em distância
   - Ganho: até 1-2 GB menos de RAM

3. **Desativar baricentricas** no driver Turnip
   - Impacto: artefatos de sombreamento em geometrias de baixa poligonalidade
   - Ganho: reduz pressão sobre GPU process

4. **Reduzir arena FEX** (se ainda não estiver no mínimo)
   - Impacto: mais GC, possível stutter
   - Ganho: ~128-256 MB (já está no mínimo segundo o resumo)

---

## Fase 2 — Build e Teste Inicial

### 2.1 Compilar APK com correções
```powershell
$env:Path = "C:\Program Files\Git\usr\bin;" + $env:Path
cd E:\SotC-Android_int
.\gradlew.bat :app:assembleDebug
```

### 2.2 Instalar no Odin 3
```powershell
E:\Hokkaido Fork\android-sdk\platform-tools\adb.exe install -r app\build\outputs\apk\debug\app-debug.apk
```

### 2.3 Teste de sessão curta (5 min)
- [ ] Abrir o jogo e jogar até confirmar que não crasha imediatamente
- [ ] Verificar com `android acao=estado` durante o jogo
- [ ] Se crashar imediatamente, revisar logs e voltar à Fase 1

---

## Fase 3 — Teste Longo (25+ minutos)

### 3.1 Monitorar memória durante gameplay
Comandos para rodar em paralelo:
```powershell
# Monitor RSS do processo do jogo
E:\Hokkaido Fork\android-sdk\platform-tools\adb.exe shell "while true; do ps | grep sotc; sleep 10; done"
```

Ou usar a ferramenta `android` com:
- `acao=estado` (ver processos e RAM livre periodicamente)
- `acao=numeros` (FPS, GPU, temperatura)
- `acao=log` (procurar por "OOM" ou "SIGSEGV")

### 3.2 Critérios de sucesso
- ✅ **Jogo roda por 25+ minutos sem crash**
- ✅ RSS do processo `:game` se estabiliza abaixo de **2.5 GB**
- ✅ RAM livre do dispositivo não cai abaixo de **0.8 GB**

### 3.3 Se ainda crashar antes de 25 min
- Aplicar redução adicional de resolução interna (0.65 ou 0.75)
- Desativar baricentricas no driver Turnip
- Reduzir número de texturas simultâneas (se houver config no jogo)
- Repetir teste

---

## Fase 4 — Validação Final

### 4.1 Teste de 1 hora (jogo contínuo)
- Jogar por pelo menos 1 hora sem crash
- Confirmar que não há memory leak progressivo

### 4.2 Documentar resultado
- Atualizar `E:\SotC-Android_int\docs\relatorio_final_oom.md` com:
  - Configurações finais aplicadas
  - Tempo máximo de jogo sem crash
  - RSS médio do processo game e GPU process
  - Resolução interna final

### 4.3 Commit no repositório (se aplicável)
- Salvar alterações nos arquivos de configuração/build

---

## Ferramentas de Apoio

### IA externa (conforme sugerido pelo usuário)
- **Google Gemini** (https://gemini.google.com): pode fornecer assistência adicional para análise de logs ou sugestões de otimização específicas do Snapdragon/Adreno

### Logs importantes
- `adb logcat` (filtros: "OOM", "SIGSEGV", "lmkd", "out of memory")
- Prints de tela via `android acao=tela` para confirmar estado visual
- Métricas de RAM via `android acao=estado`

---

## Observações
- **Package name único:** `br.com.ia.sotc.android` (já definido)
- **Não sobrescrever outros apps** no Odin 3
- Sempre tirar print da tela durante testes (regra do usuário)
- Se algo falhar, ler o erro, corrigir e tentar novamente sem parar

---

**Data de início:** 2026-12-10  
**Status atual:** Fase 1 — Mapeamento