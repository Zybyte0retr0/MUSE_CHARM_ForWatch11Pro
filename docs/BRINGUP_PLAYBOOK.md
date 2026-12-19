# Primeiro ensaio autorizado do Watch 11 Pro

**Estado atual — bloqueado.** A sequência descreve critérios para a bancada futura. Este documento não autoriza gravação, pareamento, abertura ou transmissão.

## Pré-requisitos

1. Registrar em local privado a revisão da placa, marcação do SoC, chip de toque, painel, orientação, níveis elétricos, pinos, capacidade e mapa da flash. Confirmar com documentação e medições da própria placa.
2. Obter o pacote original NJ-LFH-2.0.5 da revisão correta, validar procedência e integridade. Confirmar cópia de segurança, acesso de recuperação e método de restauração verificável. Um dump bruto e um pacote OTA têm formatos e requisitos diferentes.
3. Validar o SDK aplicável, o mapa de memória, as áreas de proteção e os setores A/B fora de boot, aplicação, dados de usuário e OTA. Fornecer evidência de cada confirmação em board_config.h. Não usar tabela de outro modelo.
4. Executar no PC `make ci`, `make ci ASSETS=` e `sh scripts/check_release_readiness.sh` com um manifesto SHA-256 confiável guardado separadamente em private/assets.sha256. Auditar o mapa definitivo com alinhamento, RAM de tarefas, heap do SDK, buffers BLE/áudio, pilha aninhada e IRQ. Testar o watchdog sem provocar falha no aparelho. A aprovação de software é só um pré-requisito.
5. Obter autorização específica do dono para o ensaio e para qualquer gravação. Preparar alimentação limitada segundo especificação da placa, monitoramento e plano de retorno. Parar em caso de aquecimento, sobretensão, queda, reset ou identidade divergente.

## Portas de validação

| Ordem | Etapa | Critério para avançar |
|---|---|---|
| 1 | Energia | Conferir tensões e corrente de repouso com o firmware original e a documentação. |
| 2 | Clock | Conferir fonte, divisor e monotonia do tick contra uma referência independente. |
| 3 | Tela | Iniciar em brilho mínimo. Conferir cores sólidas, margens, ordem RGB565, janela e limites sem rasgo. |
| 4 | Toque | Conferir os cantos e a transformação de coordenadas. Cancelar o gesto quando a leitura falhar. |
| 5 | Coroa | Uma transição por detente nos dois sentidos, sem ação durante inicialização. Medir tempos para o filtro. |
| 6 | BLE | Somente advertising autorizado, medir consumo e observar conexão, assinatura, MTU e queda no iPhone. |
| 7 | NJY | Validar offline os quadros do próprio aparelho. Com autorização, confirmar apenas a leitura conhecida de identificação. Sem ACK inventado, chat, escrita de ajustes ou atualização. |
| 8 | Áudio | Com consentimento, testar PCM local, ruído, VAD, níveis, latência e interrupção. Medir pacotes por MTU antes de habilitar transporte. |
| 9 | Muse | Validar o SDK oficial, consentimento, identidade, armazenamento seguro, sessão e voz. Medir perda do link e ausência de reenvio. |

Interromper no primeiro desvio. Registrar apenas medidas sanitizadas. RCSP requer perfil e permissão confirmados separadamente. Nenhuma parte desta sequência inclui fuzzing no dispositivo. O fluxo WhatsApp depende de captura sanitizada e teste de confirmação com conta própria.
