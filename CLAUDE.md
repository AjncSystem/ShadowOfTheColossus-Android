# Regras do projeto SotC-Android

## Idioma

- **Sempre pense e responda em português** (mensagens, relatórios, textos de status e de commit).

## Relatório contínuo (obrigatório)

- Mantenha `docs/RELATORIO.md` sempre atualizado com **o que já foi feito, o que foi tentado (e o
  resultado, inclusive o que não funcionou) e o que falta**.
- **Leia o relatório antes de começar qualquer coisa**, para não repetir trabalho nem testes.
- Atualize o relatório **a cada passo concluído ou teste feito**, não só no fim da sessão.
- Cada entrada tem data, o que foi feito/testado, o resultado medido (FPS, capturas, logs) e o
  commit, quando houver.
- Trabalho longo em segundo plano: verifique a cada ~3 minutos e diga em que estado está.

## Verificação no aparelho

- Verifique você mesmo pelo adb (instalar, abrir o jogo, capturas com `screencap`, logcat);
  só peça ao usuário o que não dá para fazer daqui (ex.: mover a câmera no jogo).
- **Se o log do jogo (`adb logcat`, tag `SotC-RT`) ficar 30 s sem nenhuma linha nova, tire uma
  captura de tela na hora** (`adb exec-out screencap -p`) e veja o que está acontecendo (erro na
  tela, travado no carregamento, jogo fechado) antes de continuar esperando.
- Antes de dizer que algo foi corrigido, confira em mais de uma captura e na mesma situação em
  que o problema aparecia.

## Releases

- Notas de release em inglês, **profissionais e com todos os detalhes dos testes**: resumo; o que mudou (com a variável que desliga); ambiente de teste (aparelho, modo de desempenho, driver, versão do jogo, método); resultados (A/B automático e medição jogando, por cena); conferência de correção; o que foi testado e não ficou; limites conhecidos; como atualizar; SHA-256. Modelo: v0.78.7.
