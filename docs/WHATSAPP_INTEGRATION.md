# Mensageria

- CONFIRMADO_POR_ANALISE_ESTATICA no relato Android, sem reprodução independente do APKS. A versão 1.5.6 contém notificações e cartões QR. A 2.1.0 contém referências a whatsmeow, Go e Firefox Desktop. Strings não identificam o protocolo de chat. Consulte [origem](ANALISE-MACTIVEPRO.md).
- CONFIRMADO_POR_CAPTURA_BLE nesta execução — nenhum fluxo.
- HIPOTESE — o MActivePro no iPhone mantém sessão e envia dados para uma interface fina no relógio. O comportamento de Android não comprova o do iOS.
- SIMULADO — njy_chat_ops.h modela eventos, não opcodes. O adaptador guarda a conversa e o rascunho. Gravar ou transcrever abre prévia. CANCEL descarta. Somente CONFIRM_SEND, gerado pelo botão ENVIAR e sem dados substitutos, autoriza o envio. O estado muda antes do callback, impedindo confirmação duplicada. Um aceite não é entrega. Perda durante envio mantém o resultado desconhecido e exige nova abertura. O simulador só conta confirmações. Nenhum dado é enviado ao Muse.
- PENDENTE_CAPTURA_BLE — pedir QR, vincular, obter lista e histórico, correlacionar identificadores de envio, recebimento, entrega e falha. Sem opcodes ou IDs de correlação verificados o adaptador real não existe. Antes de integrá-lo, rejeitar recibos de outra conversa ou sessão, invalidar prévias ao sair e limitar o tempo de espera. Não persistir QR nem credenciais no relógio.

## Alternativas

O ANCS do iOS pode expor notificações permitidas pelo usuário, mas não garante histórico ou envio de áudio. Uma ponte externa com cliente não oficial precisaria de internet, autenticação, custódia segura das sessões, avaliação de termos e de uma forma suportada de comunicação em segundo plano no iPhone. Não há garantia de custo zero ou funcionamento sem outro app. Nenhuma ponte foi criada.
