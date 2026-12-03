# Áreas de trabalho do SotC-Android

Cada assunto tem a sua área: um documento com o estado, o que foi feito, o que foi testado (com
números) e o que falta. Uma sessão de área trabalha só no seu assunto; a sessão principal
(SotC-Android) recebe os pedidos, encaminha, junta as correções, confere e publica.

| Área | Documento | Cuida de |
|---|---|---|
| Processamento | [processamento.md](processamento.md) | CPU, thread de desenho, FEX, travas, calor |
| FPS | [fps.md](fps.md) | medições, benchmarks, A/B de desempenho |
| Resolução | [resolucao.md](resolucao.md) | resolução interna e de saída, qualidade × custo |
| FSR / imagem | [fsr.md](fsr.md) | FSR 1, nitidez (RCAS), defeitos gráficos |
| Memória / estabilidade | [memoria.md](memoria.md) | fechamentos por falta de RAM, device lost, travamentos |
| Outros | [outros.md](outros.md) | launcher, idiomas, controles, som, atualização, publicação |

## Fluxo

1. **Pedido na sessão principal.** A principal identifica a área (às vezes mais de uma) e diz qual.
2. **Encaminha para a sessão da área** (abre uma nova ou continua a que já existe), com um resumo do
   problema e do que já se sabe.
3. **A sessão da área** lê o seu documento, investiga, testa e corrige **no próprio branch**
   (worktree). Atualiza o documento da área a cada teste.
4. **Devolve à principal:** o que mudou, o branch, as medições e a variável que desliga a mudança.
5. **A principal integra:** junta o branch, roda `tools/checagem.sh` (FPS, imagem, memória), e só
   então gera o APK e publica com as notas detalhadas (modelo v0.78.7).

## Regras comuns

- **Um aparelho só:** antes de usar o Odin, `tools/odin_lock.sh pegar <área>`; ao terminar,
  `tools/odin_lock.sh soltar`. Sem o cadeado, não instale nem abra o jogo.
- Toda mudança de comportamento tem uma variável para desligar e vem com A/B medido.
- Nada é publicado de uma área: publicação só pela sessão principal, com o OK do usuário.
- O diário geral continua em [../RELATORIO.md](../RELATORIO.md); o resumo vivo em
  [../REGISTRO.md](../REGISTRO.md).
