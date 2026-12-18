# Captura privada e correlação

O relógio original e o app oficial devem pertencer ao participante. Não publique logs brutos, relatórios de bug, MAC, sessões, credenciais, QR, contatos, voz ou mensagens. Use conteúdo artificial e mantenha o original em armazenamento privado. Não vincule contas de terceiros.

No iPhone, uma opção é o PacketLogger com perfil Bluetooth oficial da Apple e Mac autorizado. No Android de teste use o registro HCI do próprio aparelho, desligando-o ao terminar. O resultado Android não valida iOS. nRF Connect ajuda a listar serviços mas não registra a conversa entre dois outros participantes.

Anote o horário local com segundos e a plataforma em cada etapa. Separe por pausas de 10 segundos. Registre só o uso normal do aplicativo. Pare se houver atualização ou autenticação inesperada.

1. Reconexão, versão, produto, capacidades, tipo de telefone e hora.
2. Notificação artificial TESTE123 para o próprio usuário.
3. Se disponível, abertura do chat e solicitação de QR. Oculte os dados de vínculo.
4. Apenas se já autorizado pelo dono, estado da sessão, lista e histórico de uma conversa de teste.
5. Rascunho de texto e cancelamento. Distinguir confirmação local, aceite e entrega.
6. Transcrição curta e nota de voz separadamente. Para comparar envio e status use somente um destinatário de teste do dono e a confirmação manual no app oficial.
7. Encerrar a sessão. Se ocorrer desconexão, marcar a falha sem reenviar.

No Wireshark, identifique os handles da conexão pelas características descobertas naquele registro. Exporte somente os valores ATT de ff02 e ff03 em ordem, sem opcode ATT ou handle. Crie um TSV sem cabeçalho com quatro colunas separadas por TAB. Use um pseudônimo novo por conexão e canal, inclusive após reconectar. Não inclua QR, tokens ou sessões. Não misture os serviços AE00 e NJY. O leitor não abre btsnoop binário diretamente.

```text
00:00:01.123	s1	ff02	bc3e01010000
00:00:01.129	s1	ff03	bc3e040c4e4a2d4c
00:00:01.131	s1	ff03	46482d322e302e35bf
```

Exemplo sintético. Execute localmente `python3 tools/njy_decode.py --format tsv --json --redact --strict private/valores.tsv`. Revise a saída antes de compartilhar. Remova também os metadados de horário se montar uma tabela manual. Para comparar dois fluxos compartilhe apenas etapa, comando, sentido, comprimento, controle e resultado. Nenhum opcode desconhecido deve ser reproduzido no relógio.
