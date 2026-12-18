# Módulo independente NJY

Com firmware/ ausente, a integração fica restrita ao [simulador](../simulator/session.c). Na raiz use make test, make static (GCC), make sanitize e, depois da preparação JL701N, make pi32. Este último produz um objeto relocável, sem partida, rádio ou HAL. A demo LVGL de assinatura é compilada separadamente.

- njy_connect recebe buffers ASCII de versão e produto, capacidades cruas, percentual e base do índice de texto. Esses buffers precisam durar toda a conexão. Uma instância por conexão. Injete identificadores sintéticos apenas em testes.
- njy_dispatch aceita **um quadro NJY completo**. O adaptador ATT futuro deve delimitar mensagens e descartar fragmentos em desconexão. O código não presume que todo valor GATT será um quadro completo.
- write consome os bytes antes de retornar e sinaliza sucesso local com zero. receive recebe dados emprestados válidos durante o callback. Não reentre no mesmo contexto. Use njy_disconnect ao perder a conexão.
- njy_voice aceita suporte, sessão e bytes de voz já codificados, com controle informado pelo chamador. O callback de texto entrega UTF-16LE validado. Não há codec emulado no fio, confirmação de entrega, BLE, OTA, acesso a GPIO ou seleção automática de dispositivo.
- chat_step separa os estados de mensagem do assistente. Sem adaptador retorna NJY_UNIMPLEMENTED. Veja [limites do chat](../docs/WHATSAPP_INTEGRATION.md).

A ordem do cenário de host é artificial. O programa registra no stdout somente os sete quadros sintéticos da simulação e envia o diagnóstico ao stderr.
