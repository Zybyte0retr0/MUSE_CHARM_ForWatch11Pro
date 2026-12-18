# Continuidade do CEZBYTE CHARM · 18/12/2026

**firmware/ do PC ausente.** O checkout work partiu de a5f9f92 em origin/main. A sequência desta etapa inclui 5f82584 (auditoria), b2f75c9 (leitor), 5bc99b5 (NJY e chat), 276765c (abertura), 09b322b (inventário) e 425f333 (Muse e bancada). Confira o commit atual com `git log -1 --oneline` e a [situação por fase](docs/PROJECT_STATUS.md).

Objetivo — um Watch 11 Pro dedicado ao Muse e à comunicação, com o iPhone 16e como ponte. A [matriz](docs/COMPATIBILITY_MATRIX.md) e o [inventário](docs/ANALISE-MACTIVEPRO.md) separam dados históricos das verificações locais.

## Retomar no computador

Na raiz, execute `make test sanitize static` e `make browser`. Para o alvo experimental execute `make pi32` após a preparação da referência. Os [testes realizados](docs/TEST_REPORT.md) descrevem as dependências e o que foi pulado. Veja [assinatura](branding/README.md) para reconstruir o ELF da demo e [Muse](docs/MUSE_INTEGRATION.md) para o SDK externo.

A simulação visual não é a UI original nem faz chamadas reais. Os dois objetos PI32v2 e a demo de logo são entregáveis distintos. O adaptador do Muse não consome as mensagens de chat. Só o evento explícito de confirmação pode iniciar o envio no adaptador de chat. Não há código que conecte a um relógio real neste conjunto de testes.

## Próxima integração

1. Importar em ambiente privado o núcleo charm.c, HAL, configuração de build, testes, sprites oficiais e licenças da cópia do proprietário. Antes de mesclar, comparar a lista de comandos e o modo de desenho. O repositório atual é público. Não enviar arte proprietária ou credenciais.
2. Preservar o PNG fora do Git. Levar a abertura validada na demo para o primeiro quadro da HAL original e validar no simulador do PC. Alimentar njy_dispatch só com quadros completos. Ligar o callback de notificações ao núcleo sem ACK artificial.
3. Com dados locais reais, conferir 0x3C, 0x79, 0x67, ordem e MTU. Usar o [roteiro privado](docs/ROTEIRO-CAPTURA-BLE.md). Pedir apenas resultados sanitizados. Comparar Android e iOS antes de habilitar o chat. A consulta RCSP do guia é opcional e exige confirmação do perfil. Não há captura disponível.
4. Acompanhar o pedido do firmware original. Seguir as condições de segurança no documento de situação. Não há autorização de teste físico nesta etapa.
