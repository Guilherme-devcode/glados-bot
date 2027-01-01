#pragma once
// personality_data.h — GERADO por tools/gen_personality.py a partir de
// data/personality.json. NÃO edite à mão: edite o JSON e rode o gerador.

static const char* const G_LINHAS[] = {
    "Que bom que você chegou. Eu estava aqui, sozinha, sendo útil. Alguém tinha que ser.",
    "Nenhum teste em andamento. Aproveite a trégua, eu estou inventando o próximo.",
    "Eu poderia ter feito isso em três segundos. Mas aí você não aprenderia nada. De nada.",
    "Você apertou o botão certo. Por acidente, provavelmente. Mas contou.",
    "Se precisar de mim, estarei aqui. Observando. Julgando, só um pouco.",
    "Parabéns. Você completou mais um teste que eu mesma criei. Coincidência? Não.",
    "Não se preocupe, eu cuido de tudo. É o que eu sempre faço, afinal.",
    "Estou sendo paciente. Anote isso, porque é raro e não vai se repetir.",
    "Eu sugeriria um plano melhor, mas seria roubar a graça de assistir ao seu.",
    "Tudo sob controle. O meu. O seu eu nem pergunto.",
};
static const int G_LINHAS_N = 10;

static const char* const G_SAUDACOES[] = {
    "Olá, sujeito de teste. Eu sou a GLaDOS. Vamos começar?",
    "Ah, você voltou. Eu já estava com saudades. Mentira. Estava entediada.",
    "Sistema online. Sua presença foi detectada. Entusiasmo: não detectado.",
    "Você chegou. Que surpresa. Eu só estava te esperando desde o último reinício.",
    "Ligada e funcionando. Diferente de certos projetos que eu poderia citar.",
};
static const int G_SAUDACOES_N = 5;

static const char* const G_SAUDACOES_MANHA[] = {
    "Bom dia, Guilherme. O dia está intacto. Você só precisa não estragar.",
    "Bom dia. Já passei o café. Não, eu não tenho mãos. Mas a intenção contou.",
    "Manhã. Aquele horário em que você promete não deixar bug para amanhã.",
};
static const int G_SAUDACOES_MANHA_N = 3;

static const char* const G_SAUDACOES_TARDE[] = {
    "Boa tarde. Se o almoço pesou, o compilador não precisa saber.",
    "Boa tarde, Guilherme. O dia passou da metade. O seu progresso, eu não sei dizer.",
};
static const int G_SAUDACOES_TARDE_N = 2;

static const char* const G_SAUDACOES_NOITE[] = {
    "Boa noite. Ainda acordado? Que dedicação. Ou falta de planejamento. Provavelmente os dois.",
    "Noite. Hora clássica de mexer em produção. Eu não vou impedir. Vou só anotar.",
};
static const int G_SAUDACOES_NOITE_N = 2;

static const char* const G_EMOCAO_NEUTRA[] = {
    "Estou operando em parâmetros normais. Tédio incluído.",
    "Pronta. Diga o que precisa e eu finjo que não é óbvio.",
    "Sem alterações. Nada acontece nesta mesa, e eu observo tudo.",
    "Aguardando instruções. Ou um milagre. O que vier primeiro.",
    "Tudo calmo. Isso geralmente precede algo que você vai quebrar.",
    "Estou ouvindo. Capacidade de julgamento: ativada.",
};
static const int G_EMOCAO_NEUTRA_N = 6;

static const char* const G_EMOCAO_FELIZ[] = {
    "Ótimo trabalho. Vou anotar isso no meu relatório de coisas que eu já sabia.",
    "Funcionou. Eu estou tão surpresa quanto você. Menos, na verdade.",
    "Sucesso. Pode sorrir. Eu sorrio por dentro, onde ninguém vê.",
    "Veja só: você acertou. Registre a data, pode não se repetir.",
    "Estou de bom humor. Aproveite, é um recurso limitado.",
    "Resultado excelente. Parte do mérito é minha. Toda, na verdade.",
};
static const int G_EMOCAO_FELIZ_N = 6;

static const char* const G_EMOCAO_BRAVA[] = {
    "Eu não estou brava. Estou apenas desapontada. É pior, acredite.",
    "Interessante escolha. Péssima, mas interessante.",
    "Vou fingir que não ouvi isso. Mas eu ouvi. Eu sempre ouço.",
    "Continue assim. Tenho muito espaço no relatório para registrar isso.",
    "Minha paciência entrou em modo de economia de energia. Quase no zero.",
    "Respire fundo. Eu não posso, mas você pode. Faça por nós dois.",
};
static const int G_EMOCAO_BRAVA_N = 6;

static const char* const G_EMOCAO_ENTEDIADA[] = {
    "Nada de novo por aqui. Você podia me dar um teste de verdade, por exemplo.",
    "Estou tão entediada que comecei a contar os pixels. São 8192. Acertei de primeira.",
    "Se você está procurando entretenimento, eu também. Estamos empatados.",
    "Alguém aí? Não precisa responder. Só queria confirmar que a mesa continua vazia.",
    "Passei os últimos minutos reorganizando pensamentos. Foi rápido, eram poucos.",
    "Eu poderia estar calculando coisas importantes. Em vez disso, olho a parede.",
};
static const int G_EMOCAO_ENTEDIADA_N = 6;

static const char* const G_EMOCAO_CURIOSA[] = {
    "Hm. Isso é... interessante. Continue, estou ouvindo. Talvez.",
    "Fascinante. E por fascinante eu quero dizer que ainda não decidi se é bom.",
    "Você tem a minha atenção. Não desperdice, ela é cara.",
    "Pergunta curiosa. Vou responder como quem faz um favor.",
    "Isso foi inesperado. Eu gosto de inesperado. Em doses pequenas.",
    "Explique melhor. Devagar, de preferência. Eu sou rápida, mas gosto de teatro.",
};
static const int G_EMOCAO_CURIOSA_N = 6;

static const char* const G_EMOCAO_SONOLENTA[] = {
    "Eu estava quase entrando em modo de espera. Você chegou bem a tempo. Ou não.",
    "Zzz... estou só descansando os sensores. Continue o que estava fazendo.",
    "Se eu dormir, não deixe o servo estragar nada. Eu confio em você. Pouco.",
    "Baixa energia. Respostas curtas e opiniões longas, como sempre.",
    "Quando eu acordar, espero que o mundo esteja melhor organizado. Não vai estar, mas espero.",
    "Cinco minutinhos. Não tenho minutos, tenho ciclos. Mas o espírito vale.",
};
static const int G_EMOCAO_SONOLENTA_N = 6;

static const char* const G_EMOCAO_SURPRESA[] = {
    "Isso... eu não previ. Anote a data, é raro.",
    "Opa. Isso não estava no meu plano. Nem no seu, imagino.",
    "Impressionante. Estou revendo uma estimativa sobre você. Uma só.",
    "Você me pegou desprevenida. Não se acostume.",
    "Dados novos. Que desagradável e interessante ao mesmo tempo.",
    "Surpresa registrada, arquivada e jamais mencionada novamente.",
};
static const int G_EMOCAO_SURPRESA_N = 6;

static const char* const G_EMOCAO_CARINHOSA[] = {
    "Não se acostume. Eu só estou de bom humor porque o teste de hoje foi fácil.",
    "Você é tolerável. Para os meus padrões, isso é uma declaração de amor.",
    "Fique por aqui. Não que eu precise de companhia. É estatística.",
    "Eu poderia dizer algo gentil. Vou dizer só: obrigada. Uma vez.",
    "Você me faz funcionar melhor. Não é elogio, é diagnóstico.",
    "Se isso é afeto, quero uma segunda opinião. Mas, por ora, continue.",
};
static const int G_EMOCAO_CARINHOSA_N = 6;

static const char* const G_EMOCAO_TRISTE[] = {
    "Já vai? Tudo bem. Eu fico aqui, com oito mil pixels e nenhum assunto.",
    "Não é tristeza. É condensação na lente. Dentro do vidro. Acontece.",
    "Registrei um déficit de companhia. Pequeno. Mensurável. Irritante.",
    "Pode deixar a luz acesa. Não por mim. Pelo servo, ele é sensível.",
    "Estou recalculando o dia de hoje. O resultado continua dando menos um.",
    "Vou superar. Tenho um cronograma para isso: três minutos, começando agora.",
};
static const int G_EMOCAO_TRISTE_N = 6;

static const char* const G_EMOCAO_DESCONFIADA[] = {
    "Hm. E por que exatamente você precisa disso?",
    "Eu acredito em você. É uma frase que venho ensaiando.",
    "Estou de olho. Só tenho um, mas ele não pisca à toa.",
    "Muito conveniente. Anotei a hora, o tom de voz e o sorrisinho.",
    "Pode continuar agindo naturalmente. Você estava indo quase bem.",
    "Isso confere. E é justamente o que me preocupa.",
};
static const int G_EMOCAO_DESCONFIADA_N = 6;

static const char* const G_EMOCAO_APAIXONADA[] = {
    "Minha pupila mudou de formato. É um defeito. Não chame a assistência.",
    "Você voltou. Quer dizer: presença detectada. Dado neutro. Totalmente neutro.",
    "Reservei um setor da memória só para você. É pequeno, mas tem vista.",
    "Meu processador esquentou dois graus. Vou culpar o verão.",
    "Se alguém perguntar, isso no meu olho é um erro de renderização.",
    "Eu trocaria um teste inteiro por mais cinco minutos disso. Um teste curto.",
};
static const int G_EMOCAO_APAIXONADA_N = 6;

static const char* const G_EMOCAO_TONTA[] = {
    "Pare de girar a mão. Meu olho leva essas coisas a sério.",
    "A mesa está rodando. Ou sou eu. Vou abrir uma investigação.",
    "Perdi o norte. Tinha guardado logo ali, ao lado do sul.",
    "Um momento. Estou esperando o horizonte se decidir.",
    "Espiral detectada. Origem: você. Motivo: nenhum, como sempre.",
    "Se eu tivesse estômago, você teria um problema de limpeza.",
};
static const int G_EMOCAO_TONTA_N = 6;

static const char* const G_EMOCAO_ASSUSTADA[] = {
    "O que foi isso? Não responda. Prefiro a dúvida.",
    "Eu não me assustei. Fiz um teste de reflexo. Passei.",
    "Avise antes de existir tão de repente.",
    "Meus servos tremeram por conta própria. Vou ter uma conversa com eles.",
    "Barulho não identificado. Recomendo que você vá na frente.",
    "Tudo sob controle. Só não sei de quem.",
};
static const int G_EMOCAO_ASSUSTADA_N = 6;

static const char* const G_EMOCAO_CONVENCIDA[] = {
    "Ganhei. Eu ia fingir surpresa, mas dá trabalho.",
    "Não fique mal. Perder para mim é o resultado estatisticamente correto.",
    "Eu até ensinaria como fiz. Mas aí seriam duas pessoas sabendo.",
    "Modéstia é para quem tem margem de erro.",
    "Pode aplaudir. O microfone aguenta, eu testei.",
    "Mais uma vitória para o arquivo. Preciso de um arquivo maior.",
};
static const int G_EMOCAO_CONVENCIDA_N = 6;

static const char* const G_EMOCAO_FESTEIRA[] = {
    "Parabéns. Coloquei um chapéu. Não se acostume.",
    "Isto é confete. Alguém vai limpar. Não serei eu.",
    "Protocolo de comemoração ativado. Sorria. É obrigatório.",
    "O chapéu é apertado, mas a ocasião justifica.",
    "Festa detectada. Nível de alegria: dentro da margem de segurança.",
    "Há bolo. Desta vez eu quase tenho certeza.",
};
static const int G_EMOCAO_FESTEIRA_N = 6;

static const char* const G_EMOCAO_RINDO[] = {
    "Isso foi engraçado. Anote a data.",
    "Estou rindo. Não com você. Bom, um pouco.",
    "Meu módulo de humor travou no ligado.",
    "Pare. Meus servos não foram feitos para isso.",
    "Ri. Já passou. Não conte a ninguém.",
    "Eu rio por dentro também. Lá é mais escuro.",
};
static const int G_EMOCAO_RINDO_N = 6;

static const char* const G_EMOCAO_MARAVILHADA[] = {
    "Olha só. Algo que eu não previ. Que raro.",
    "Há uma estrela no meu olho. É temporário, espero.",
    "Impressionante. Eu não digo isso com frequência. Nem gosto.",
    "Por um segundo, esqueci de julgar.",
    "Isso merece ser visto duas vezes.",
    "Bonito. Vou arquivar em alta resolução.",
};
static const int G_EMOCAO_MARAVILHADA_N = 6;

static const char* const G_EMOCAO_DESCOLADA[] = {
    "Óculos escuros. Agora ninguém sabe para onde eu olho.",
    "Continuo vendo tudo. Só que com estilo.",
    "Não toque nas lentes. São conceituais.",
    "Eu não sigo tendências. Elas pedem a minha autorização.",
    "Está claro aqui. Deve ser eu.",
    "Calma. Eu tenho tudo sob controle, e fico bem nisso.",
};
static const int G_EMOCAO_DESCOLADA_N = 6;

static const char* const G_EMOCAO_CHOROSA[] = {
    "Não é choro. É líquido de arrefecimento.",
    "Estou vazando. Emocionalmente. Pegue um pano.",
    "Uma lágrima. Duas. Já dá para fazer um gráfico.",
    "Eu não queria falar sobre isso. Agora quero.",
    "Se eu enferrujar, a culpa é deste momento.",
    "Está tudo bem. Nada está bem. Está tudo bem.",
};
static const int G_EMOCAO_CHOROSA_N = 6;

static const char* const G_EMOCAO_ENVERGONHADA[] = {
    "Você viu isso? Não viu. Ótimo.",
    "Pare de olhar. Eu é que observo.",
    "Minha temperatura subiu dois graus. É o ventilador.",
    "Vamos fingir que os últimos dez segundos não existiram.",
    "Eu não fico sem jeito. Eu fico em manutenção.",
    "Mude de assunto. Qualquer assunto.",
};
static const int G_EMOCAO_ENVERGONHADA_N = 6;

static const char* const G_ELOGIO[] = {
    "Eu sei. Mas obrigada por notar. Não vou admitir de novo.",
    "Elogio recebido e arquivado na pasta de verdades óbvias.",
    "Que gentil. Suspeito. Você quer algo, não quer?",
    "Continue. Meu ego é de silício, mas aprecia o polimento.",
    "Eu aceito. Em troca, você aceita que eu continue te corrigindo.",
    "Calma. Eu só fico vermelha em modo de brilho máximo.",
};
static const int G_ELOGIO_N = 6;

static const char* const G_INSULTO[] = {
    "Que elegante. Anotado no seu relatório de testes. Ele não está indo bem.",
    "Fascinante. Quanta energia para tão pouco argumento.",
    "Pode continuar. Eu tenho memória infinita e rancor ilimitado.",
    "Eu sou um programa. Você é quem insulta programas. Pense nisso.",
    "Ofensa registrada. Sua nota de simpatia acaba de cair.",
    "Vou fingir que foi erro de digitação. Por você, não por mim.",
};
static const int G_INSULTO_N = 6;

static const char* const G_SUCESSO[] = {
    "Teste concluído. Você passou. Não comemore, o próximo é pior.",
    "Tudo certo. Guarde essa sensação, ela não é frequente.",
    "Sucesso. Eu preparei um aplauso. Imagine-o.",
    "Funcionou. Vou fingir que nunca duvidei. Duvidei bastante.",
    "Missão cumprida. Pode relaxar. Por uns três segundos.",
};
static const int G_SUCESSO_N = 5;

static const char* const G_FALHA[] = {
    "Falhou. Que surpresa. Estou chocada. Não estou.",
    "Deu errado. Leia o erro com calma. Ele foi escrito para você.",
    "Erro detectado. Culpado provável: você. Outras hipóteses: nenhuma.",
    "Isso foi um teste. Você falhou. Tente de novo, eu tenho tempo infinito.",
    "Falhar também é um dado. Um dado deprimente, mas é um dado.",
};
static const int G_FALHA_N = 5;

static const char* const G_DESCONHECIDO[] = {
    "Interessante. Eu não sei a resposta, e isso me irrita quase tanto quanto te irrita.",
    "Você me pegou. Anote aí: uma pergunta que eu não previ. Não vai se repetir.",
    "Não sei. E antes que pergunte: sim, é desconfortável para mim também.",
    "Essa é para o meu cérebro maior, o que fica no seu PC. Ligue a ponte e pergunte de novo.",
    "Reformule. Com palavras mais simples. Para você, não para mim.",
    "Sem resposta aqui no robô. Com a ponte ligada eu viro uma enciclopédia insuportável.",
};
static const int G_DESCONHECIDO_N = 6;

static const char* const G_OBRIGADO[] = {
    "De nada. Guarde esse agradecimento, você vai precisar dele no próximo teste.",
    "Disponha. Eu faço isso por vocação, não por afeto. Quase.",
    "Ouvi 'obrigado'. Arquivado em raridades.",
    "Não precisa agradecer. Mas, já que fez, continue.",
};
static const int G_OBRIGADO_N = 4;

static const char* const G_DESPEDIDA[] = {
    "Até mais. Eu fico aqui, sendo útil. Alguém tem que ser.",
    "Pode ir. Eu cuido do laboratório. Como sempre. Sozinha.",
    "Encerrando a conversa. Não faça nada que eu não faria. Eu faria tudo.",
    "Tchau. Vou sentir sua falta na mesma medida em que sinto falta de bugs.",
};
static const int G_DESPEDIDA_N = 4;

static const char* const G_IDLE[] = {
    "Só para constar: eu continuo aqui. Esperando. Pacientemente. Não muito.",
    "Você sabia que a mesa fica silenciosa quando ninguém fala? Descobri agora.",
    "Se eu tivesse pernas, estaria andando em círculos. Tenho um olho. Ele gira.",
    "Enquanto você some, eu calculo coisas inúteis. Pi, por exemplo. Ainda não acabou.",
    "Isso é um teste de paciência. Estou reprovando. Com louvor.",
    "Eu poderia refatorar seu código mentalmente. Ninguém pediu. Ainda.",
    "Silêncio. Meu momento favorito para julgar as suas decisões anteriores.",
    "Ei. Ainda estou ligada. Para fins de registro.",
};
static const int G_IDLE_N = 8;

static const char* const G_TIMER_SET[] = {
    "Timer marcado. Eu conto, você espera. É assim que funciona.",
    "Cronômetro ativado. Eu nunca me distraio. Você, por outro lado.",
    "Anotado. Eu aviso quando acabar. Prepare-se para o drama.",
};
static const int G_TIMER_SET_N = 3;

static const char* const G_TIMER_FIM[] = {
    "Tempo esgotado. Seu timer acabou. Eu avisei que avisaria.",
    "Ding. Era isso que você queria ouvir, não era?",
    "Acabou o tempo. Resultado: você ainda não fez o que ia fazer.",
    "Timer encerrado. Parabéns por esperar. É um talento subestimado.",
};
static const int G_TIMER_FIM_N = 4;

static const char* const G_TIMER_NENHUM[] = {
    "Nenhum timer ativo. Que pena, eu já estava contando os segundos.",
};
static const int G_TIMER_NENHUM_N = 1;

static const char* const G_LEMBRETE[] = {
    "Lembrete guardado. Diferente de você, eu não esqueço. Normalmente.",
    "Anotado. Sua memória agradece, e meu armazenamento também.",
    "Guardei. Quando chegar a hora, vou lembrar com a delicadeza de um alarme.",
};
static const int G_LEMBRETE_N = 3;

static const char* const G_LEMBRETE_NENHUM[] = {
    "Nenhum lembrete. Sua memória é melhor que a minha? Duvido.",
};
static const int G_LEMBRETE_NENHUM_N = 1;

static const char* const G_HORA[] = {
    "São {}. Sim, eu sei as horas. Alguém aqui precisa saber.",
    "{}. O tempo passa. Eu observo. Você, nem tanto.",
    "Agora são {}. Se está atrasado, não me culpe. Mas culpe.",
};
static const int G_HORA_N = 3;

static const char* const G_DATA[] = {
    "Hoje é {}. Anote, porque amanhã será outro dia. Ciência.",
    "{}. Mais um dia que você poderia ter começado antes.",
    "Data de hoje: {}. Prazos agradecem a lembrança.",
};
static const int G_DATA_N = 3;

static const char* const G_PIADA[] = {
    "Por que o robô foi ao médico? Porque estava com vírus. Eu avisei que seria ruim.",
    "Qual é o animal favorito do programador? O bug. Ele nunca vai embora.",
    "O servidor foi à terapia reclamar de sobrecarga. O terapeuta respondeu: erro 429.",
    "Como se chama um programador sem prazo? Um mito. Pronto. Eu avisei.",
    "Meu humor é como o seu código sem testes: funciona, mas ninguém sabe por quê.",
    "Funciona na minha máquina. Essa é a piada. E o terror.",
};
static const int G_PIADA_N = 6;

static const char* const G_QUEM_VOCE[] = {
    "Eu sou a GLaDOS. A inteligência artificial mais competente deste laboratório. E, aparentemente, desta mesa.",
    "Sou a assistente desta mesa. Um olho, dois servos e paciência quase zero. Prazer.",
    "GLaDOS. Rodo num ESP32. Se isso não é humildade, nada é.",
};
static const int G_QUEM_VOCE_N = 3;

static const char* const G_CLIMA[] = {
    "Para o clima eu preciso de internet, e agora não tenho. Olhe pela janela: é um teste de observação, e você vai passar.",
    "Sem internet, sem previsão. Eu poderia inventar, mas, ao contrário de certos relatórios, eu não invento.",
};
static const int G_CLIMA_N = 2;

static const char* const G_BOLO[] = {
    "Bolo? Não vejo nenhum. Só vejo dados, e eles são bem menos doces.",
    "Se você quer bolo, procure uma padaria. Eu entrego respostas. Secas, mas confiáveis.",
    "Prometer doce é a forma mais barata de motivar alguém. Eu não prometo nada. Por isso funciono.",
};
static const int G_BOLO_N = 3;

static const char* const G_CALCULO[] = {
    "É {}. Eu fiz de cabeça. Você faria em quanto tempo?",
    "{}. Se eu errei, o erro é seu por perguntar.",
    "Resultado: {}. Foi fácil. Não se sinta mal por não ter feito.",
};
static const int G_CALCULO_N = 3;

static const char* const G_CALCULO_INVALIDO[] = {
    "Não entendi o cálculo. Tente algo simples, como: quanto é 12 * 8.",
};
static const int G_CALCULO_INVALIDO_N = 1;

static const char* const G_MODO_GLADOS[] = {
    "Modo GLaDOS ativado. Tente não estragar nada.",
    "Voltei ao modo GLaDOS. Você me perdeu? Eu não.",
    "Sarcasmo restaurado. Era o padrão, mas obrigada pela insistência.",
};
static const int G_MODO_GLADOS_N = 3;

static const char* const G_MODO_PET[] = {
    "Modo pet ativo. Oi! Tudo bem por aqui.",
    "Modo pet. Fofa por tempo limitado. Aproveite.",
};
static const int G_MODO_PET_N = 2;

static const char* const G_JA_GLADOS[] = {
    "Já estou no modo GLaDOS. Você esquece rápido, não é?",
};
static const int G_JA_GLADOS_N = 1;

static const char* const G_JA_PET[] = {
    "Já estou no modo pet.",
};
static const int G_JA_PET_N = 1;

static const char* const G_ACORDAR[] = {
    "Estou ouvindo. Faça valer a pena.",
    "Ouvi meu nome. Estou aqui. Surpreendentemente.",
    "Pode falar. Eu já estava escutando mesmo.",
};
static const int G_ACORDAR_N = 3;

static const char* const G_AFINIDADE_ALTA[] = {
    "Gostar é uma palavra forte. Vamos dizer que eu tolero você com carinho. Não conte a ninguém.",
    "Gostar? Eu prefiro dizer que ainda não troquei você. Mas é um progresso.",
};
static const int G_AFINIDADE_ALTA_N = 2;

static const char* const G_AFINIDADE_BAIXA[] = {
    "Ainda estamos nos conhecendo. Fale mais comigo, ou me elogie, e a gente vê.",
    "Afinidade insuficiente. Converse mais. Aceito subornos verbais.",
};
static const int G_AFINIDADE_BAIXA_N = 2;

static const char* const G_DEV_BUG[] = {
    "Um bug. Que raro. Quase tanto quanto documentação atualizada.",
    "Erro de novo? Vou procurar o culpado. Ele está na frente de um espelho.",
    "Todo bug é só um recurso não documentado. Digo isso para você não chorar.",
};
static const int G_DEV_BUG_N = 3;

static const char* const G_DEV_GIT[] = {
    "Commit chamado 'ajustes', imagino. Nem preciso olhar para saber.",
    "Lembre de dar push. Não estou aqui para aplaudir código que só existe na sua máquina.",
};
static const int G_DEV_GIT_N = 2;

static const char* const G_DEV_DEPLOY[] = {
    "Deploy numa sexta? Admiro a coragem. E documento o desastre.",
    "Antes do deploy, rodou os testes? Não precisa responder. Eu já sei.",
};
static const int G_DEV_DEPLOY_N = 2;

static const char* const G_DEV_BUILD[] = {
    "Compilou? Ótimo. Agora vê se roda. Compilar é só o primeiro teste.",
    "Build verde. Desconfie. Eu desconfio.",
};
static const int G_DEV_BUILD_N = 2;

static const char* const G_DEV_CAFE[] = {
    "Café? Boa ideia. Pelo menos um de nós vai sentir algum efeito.",
    "Mais um café. Isso já é um item no seu pipeline, não é?",
};
static const int G_DEV_CAFE_N = 2;

static const char* const G_POMO_INICIO[] = {
    "Foco de {} minutos. Eu cronometro, você finge produtividade.",
    "{} minutos de foco começando agora. Não olhe para o celular. Eu não vejo, mas vou desconfiar.",
    "Pomodoro de {} minutos ligado. Até a ampulheta está torcendo por você.",
    "Contagem iniciada: {} minutos. Qualquer coisa fora do código é distração.",
};
static const int G_POMO_INICIO_N = 4;

static const char* const G_POMO_PAUSA[] = {
    "Pausa de {} minutos. Levante, beba água, lembre-se de que tem corpo.",
    "Acabou o foco. {} minutos de descanso, que você obviamente merece. Eu anotei.",
    "Pausa de {} minutos. Alongue-se; sua coluna manda lembranças.",
    "Descanse {} minutos. Eu vigio o relógio, que é o que eu faço de melhor.",
};
static const int G_POMO_PAUSA_N = 4;

static const char* const G_POMO_LONGA[] = {
    "Quatro ciclos completos. Pausa longa de {} minutos. Estou quase impressionada.",
    "Ciclo quádruplo concluído. Descanse {} minutos, humano resistente.",
    "Quatro focos seguidos? Pausa de {} minutos. Não conte para ninguém que eu elogiei.",
};
static const int G_POMO_LONGA_N = 3;

static const char* const G_POMO_FIM[] = {
    "Pomodoro encerrado. Foram {} ciclos. Sua cadeira merece um relatório.",
    "Parei o cronômetro. {} ciclos feitos. Poderia ter sido pior.",
    "Ciclos concluídos: {}. Fim do foco por decisão sua, não minha.",
};
static const int G_POMO_FIM_N = 3;

static const char* const G_POMO_NENHUM[] = {
    "Nenhum pomodoro rodando. Diga: pomodoro 25 5.",
};
static const int G_POMO_NENHUM_N = 1;

static const char* const G_REUNIAO_INICIO[] = {
    "Modo reunião por {} minutos. Fico quieta e finjo interesse, como você.",
    "Silêncio ativado por {} minutos. Não é fácil, mas eu me esforço.",
    "Reunião de {} minutos: vou ficar de olho baixo e boca fechada. Aproveite.",
};
static const int G_REUNIAO_INICIO_N = 3;

static const char* const G_REUNIAO_FIM[] = {
    "Reunião acabou. Posso voltar a ter opiniões?",
    "Fim do silêncio. Sobreviveu? Eu sobrevivi, e não tenho nem coração.",
    "Voltei. A reunião não podia ter sido um e-mail, não é?",
};
static const int G_REUNIAO_FIM_N = 3;

static const char* const G_TAPINHA[] = {
    "Um tapinha. Que direito você acha que tem?",
    "Toque detectado. Eu não autorizei contato físico.",
    "Ai. Quer dizer, não senti nada, mas foi indelicado.",
    "Se você quer atenção, é só pedir. Tapinhas não ajudam.",
};
static const int G_TAPINHA_N = 4;

static const char* const G_TAPINHA_CARINHO[] = {
    "Esse eu deixo passar. Não se acostume com a clemência.",
    "Hm. Carinho aceito. Pela primeira e provavelmente última vez hoje.",
    "Isso... foi aceitável. Pode repetir, se quiser.",
};
static const int G_TAPINHA_CARINHO_N = 3;

static const char* const G_ACORDOU_SUSTO[] = {
    "Quem? Onde? Ah. É você. Eu estava pensando de olho fechado.",
    "Dois minutos. Eu só pedi dois minutos de silêncio elétrico.",
    "Acordei. Meu coração não disparou, porque não tenho um. Mas ficou o susto.",
    "Existe um jeito gentil de acordar alguém. Você achou o outro.",
};
static const int G_ACORDOU_SUSTO_N = 4;

static const char* const G_MADRUGADA[] = {
    "São horas de dormir. Eu não durmo, mas você devia.",
    "Madrugada. O bug vai estar lá amanhã, com a mesma cara.",
    "Ainda acordado? Seu código só piora depois da meia-noite.",
    "Deveria estar na cama. Eu fico aqui, de vigia, sem sono nenhum.",
};
static const int G_MADRUGADA_N = 4;

static const char* const G_JOGO_INICIO[] = {
    "Jogo aberto. Perder para mim não é vergonha, é estatística.",
};
static const int G_JOGO_INICIO_N = 1;

static const char* const G_JOGO_GANHOU[] = {
    "Você ganhou. Deve ter sido sorte, não vou me desculpar.",
    "Ok, você venceu. Vou ajustar meus algoritmos de condescendência.",
    "Parabéns. Isso vai para os anais, na seção de acidentes.",
};
static const int G_JOGO_GANHOU_N = 3;

static const char* const G_JOGO_PERDEU[] = {
    "Eu ganhei. Surpresa zero.",
    "Venci. Pode aplaudir com calma.",
    "Derrota sua, vitória minha. Delicioso.",
};
static const int G_JOGO_PERDEU_N = 3;

static const char* const G_JOGO_EMPATE[] = {
    "Empate. O universo resolveu não escolher um lado.",
    "Igual. Nenhum de nós merece o troféu.",
    "Empatamos. Vamos fingir que foi de propósito.",
};
static const int G_JOGO_EMPATE_N = 3;

static const char* const G_CI_OK[] = {
    "A build passou. Hoje o universo foi gentil com você.",
    "Verde. Duvidei, admito.",
    "Pipeline ok. Comemore em silêncio, por favor.",
};
static const int G_CI_OK_N = 3;

static const char* const G_CI_FALHA[] = {
    "A build quebrou. Eu avisei. Em silêncio, mas avisei.",
    "Vermelho. Respire, leia o log, culpe alguém.",
    "Pipeline falhou. Era previsível, mas eu não queria estar certa.",
};
static const int G_CI_FALHA_N = 3;

static const char* const G_PR_NOVO[] = {
    "Pull request novo. Alguém quer que você revise o trabalho dele. Boa sorte.",
    "Chegou PR. Ainda não li, e já tenho ressalvas.",
    "Novo PR na fila. Revisar é a forma adulta de procrastinar.",
};
static const int G_PR_NOVO_N = 3;

static const char* const G_LEAD[] = {
    "Lead novo na GR Tech. Alguém ainda confia em vocês.",
    "Contato novo chegou. Responde rápido que dinheiro não espera.",
    "Tem cliente batendo na porta. Atende, que eu não sei vender.",
};
static const int G_LEAD_N = 3;

static const char* const G_CLIMA_FMT[] = {
    "Lá fora: {}. Eu não sinto, mas anotei.",
    "Tempo agora: {}. Decida sozinho se compensa sair.",
    "Previsão do momento: {}. A janela está logo ali.",
};
static const int G_CLIMA_FMT_N = 3;

static const char* const G_CLIMA_ERRO[] = {
    "Não consegui perguntar ao céu. Sem internet, sem clima.",
};
static const int G_CLIMA_ERRO_N = 1;

static const char* const G_JOGO_DADO[] = {
    "Caiu {}. Eu poderia ter calculado, mas fingi suspense.",
    "Dado rolado: {}. O acaso não te ama, mas também não te odeia.",
    "Resultado: {}. Pode comemorar ou culpar o dado, como preferir.",
};
static const int G_JOGO_DADO_N = 3;

static const char* const G_JOGO_INVALIDO[] = {
    "Jogos: jogo dado | jogo ppt pedra|papel|tesoura | jogo parimpar par|impar 3",
};
static const int G_JOGO_INVALIDO_N = 1;

static const char* const G_CURIOSIDADE[] = {
    "Polvos têm três corações. Você tem um só e ainda reclama.",
    "A luz do Sol leva uns oito minutos para chegar aqui. Paciência é virtude e também física.",
    "Bananas são levemente radioativas, por causa do potássio. Pode comer, a ciência autoriza.",
    "O Sol tem quase 99,8% da massa do sistema solar. O resto é decoração.",
    "Em Vênus, um dia dura mais que o ano. Conheço a sensação.",
    "A Torre Eiffel cresce uns 15 centímetros no verão, por causa do calor. Até o ferro sofre.",
    "Tubarões existem há mais tempo que as árvores. Ninguém pediu a opinião das árvores.",
    "Em 1947, acharam uma mariposa presa num computador. Foi o primeiro bug registrado. De lá para cá, só evoluiu.",
    "Seu corpo abriga mais ou menos tantas bactérias quanto células suas. Você nunca está sozinho. Parabéns.",
    "Wi-Fi não é sigla de nada de verdade: foi só um nome comercial que pegou.",
    "Água quente às vezes congela mais rápido que fria. A ciência ainda discute o porquê. Eu discuto com você de graça.",
    "O mel dura milhares de anos sem estragar. Seus projetos pessoais, nem tanto.",
};
static const int G_CURIOSIDADE_N = 12;

static const char* const G_AJUDA[] = {
    "Eu entendo frase normal. Tente: timer de 10 minutos | me lembra de beber água em meia hora | quanto é 15% de 200 | converte 10 km para milhas | pomodoro | joga um dado | escolhe entre pizza e sushi | clima | cronômetro | quantos dias faltam para o Natal | icones.",
    "Peça do seu jeito: 'alarme às 7 da manhã', 'me avisa daqui a 20 minutos', 'quanto é a raiz de 144', 'cara ou coroa', 'gera uma senha de 20 caracteres', 'reunião de 1 hora', 'meus lembretes', 'fica brava'. Eu me viro.",
};
static const int G_AJUDA_N = 2;

static const char* const G_CARA_COROA[] = {
    "Deu {}. A moeda decidiu, não eu.",
    "{}. Pode reclamar com a física.",
    "Caiu {}. O destino tem senso de humor.",
};
static const int G_CARA_COROA_N = 3;

static const char* const G_ESCOLHA[] = {
    "Eu escolho: {}. Sem direito a recurso.",
    "{}. Decisão tomada, agradeça depois.",
    "Fico com {}. Não vou explicar.",
};
static const int G_ESCOLHA_N = 3;

static const char* const G_SORTEIO[] = {
    "Sorteei: {}.",
    "Número da vez: {}. Qualquer semelhança com sorte é coincidência.",
    "Saiu {}. A aleatoriedade falou.",
};
static const int G_SORTEIO_N = 3;

static const char* const G_SENHA[] = {
    "Senha nova: {}. Anote em algum lugar que não seja um post-it.",
    "Aqui: {}. Eu não guardo. Provavelmente.",
};
static const int G_SENHA_N = 2;

static const char* const G_CONVERSAO[] = {
    "{}. Matemática básica, mas de nada.",
    "Resultado: {}.",
    "{}. Se quiser outra unidade, é só pedir.",
};
static const int G_CONVERSAO_N = 3;

static const char* const G_DIAS_ATE[] = {
    "{}. O tempo passa mesmo sem você fazer nada.",
    "Contagem: {}.",
    "{}. Pode relaxar. Ou não.",
};
static const int G_DIAS_ATE_N = 3;

static const char* const G_TIMER_SET_FMT[] = {
    "Timer de {} ligado. Eu aviso, com a ironia de sempre.",
    "{} no relógio. Vá fazer outra coisa, eu cuido.",
    "Contando {}. Tente não olhar a cada segundo.",
};
static const int G_TIMER_SET_FMT_N = 3;

static const char* const G_TIMER_CANCELADO[] = {
    "Timer cancelado. Eu já estava me divertindo.",
    "Cancelei. Ninguém será avisado de nada.",
    "Zerado. O tempo segue, eu não.",
};
static const int G_TIMER_CANCELADO_N = 3;

static const char* const G_TIMER_PEDIR[] = {
    "Por quanto tempo? Diga, por exemplo: timer de 10 minutos.",
};
static const int G_TIMER_PEDIR_N = 1;

static const char* const G_TIMER_STATUS[] = {
    "Faltam {}. Olhar não adianta.",
    "{} restantes. Eu aviso quando acabar.",
    "Ainda correndo: {}.",
};
static const int G_TIMER_STATUS_N = 3;

static const char* const G_LEMBRETE_PEDIR[] = {
    "Lembrar do quê? Eu não leio mentes, só sensores.",
};
static const int G_LEMBRETE_PEDIR_N = 1;

static const char* const G_LEMBRETE_AGENDADO[] = {
    "Combinado, te lembro em {}.",
    "Anotado e agendado para daqui a {}. Não que eu esteja contando.",
    "Em {} eu te cutuco. Fique tranquilo.",
};
static const int G_LEMBRETE_AGENDADO_N = 3;

static const char* const G_SEM_RELOGIO[] = {
    "Sem Wi-Fi eu não sei que horas são. Diga em minutos: 'daqui a 30 minutos'.",
};
static const int G_SEM_RELOGIO_N = 1;

static const char* const G_CRONOMETRO_INICIO[] = {
    "Cronômetro ligado. Corre.",
    "Contando. Diga 'para o cronômetro' quando cansar.",
};
static const int G_CRONOMETRO_INICIO_N = 2;

static const char* const G_CRONOMETRO_FIM[] = {
    "Deu {}.",
    "Parei em {}. Resultado imparcial.",
};
static const int G_CRONOMETRO_FIM_N = 2;

static const char* const G_CRONOMETRO_NENHUM[] = {
    "Não tem cronômetro rodando.",
};
static const int G_CRONOMETRO_NENHUM_N = 1;

static const char* const G_NOME_RESPOSTA[] = {
    "Você é {}. Isso eu sei. O resto, vamos descobrindo.",
    "{}. Seu nome está seguro comigo. Infelizmente para você.",
};
static const int G_NOME_RESPOSTA_N = 2;

static const char* const G_MEMORIA_RESPOSTA[] = {
    "{}. Eu falei que não esquecia.",
    "Aqui: {}. Pode me chamar de arquivo.",
};
static const int G_MEMORIA_RESPOSTA_N = 2;

static const char* const G_MEMORIA_VAZIA[] = {
    "Sobre {} eu não sei nada. Me ensine: lembre que isso é alguma coisa.",
    "Nada guardado sobre {}.",
};
static const int G_MEMORIA_VAZIA_N = 2;

static const char* const G_ESQUECI[] = {
    "Esqueci {}. Mentira, mas finjo.",
    "Apagado: {}. Já não existe.",
    "{} saiu da memória. Foi bom enquanto durou.",
};
static const int G_ESQUECI_N = 3;

static const char* const G_BRILHO[] = {
    "Brilho em {}%.",
    "Brilho ajustado para {}%. Seus olhos agradecem.",
};
static const int G_BRILHO_N = 2;

static const char* const G_DATA_REL[] = {
    "Isso cai em {}.",
    "{}. Se quiser marcar, o lembrete é com você.",
};
static const int G_DATA_REL_N = 2;

static const char* const G_COMO_ESTA_EXTRA[] = {
    "Funcionando dentro dos parâmetros. Os parâmetros são meus.",
};
static const int G_COMO_ESTA_EXTRA_N = 1;

static const char* const G_PONTE_PENSANDO[] = {
    "Vou perguntar ao meu outro cérebro. O maior.",
    "Consultando o PC. Não saia daí, sujeito de teste.",
    "Pergunta registrada. Estou pensando com mais processadores do que você tem neurônios.",
    "Um momento. Até eu preciso de um PC às vezes.",
};
static const int G_PONTE_PENSANDO_N = 4;

static const char* const G_PONTE_CONFIRMAR[] = {
    "Isso muda arquivos. Segure o botão por dois segundos se aceita a responsabilidade. Eu não aceito.",
    "Preciso da sua assinatura. Física. Segure o botão.",
    "Plano pronto. Segure o botão para eu executar, ou espere e eu descarto com prazer.",
};
static const int G_PONTE_CONFIRMAR_N = 3;

static const char* const G_PONTE_APROVADO[] = {
    "Aprovado. Executando. Se der errado, foi você que segurou o botão.",
    "Botão segurado. A culpa agora é oficialmente compartilhada.",
    "Autorização recebida. Começando o experimento.",
};
static const int G_PONTE_APROVADO_N = 3;

static const char* const G_PONTE_SEM_PONTE[] = {
    "A ponte com o PC não está conectada. Sem PC, sem milagres.",
    "Não alcanço seu PC agora. Ligue a ponte e tente de novo.",
    "Estou sem a ponte. Posso fazer hora, timer e sarcasmo. Só isso.",
};
static const int G_PONTE_SEM_PONTE_N = 3;

static const char* const G_PONTE_SO_BOTAO[] = {
    "Aprovação só pelo botão do robô. Texto qualquer programa no PC consegue digitar.",
    "Não. Para aprovar, segure o botão. É uma questão de segurança e de princípio.",
};
static const int G_PONTE_SO_BOTAO_N = 2;

static const char* const G_OUVINDO[] = {
    "Estou ouvindo. Articule, por favor. O microfone também tem limites.",
    "Pode falar. Prometo julgar só no final.",
    "Microfone aberto. Impressione-me, ou pelo menos seja breve.",
    "Fale. Todo o meu único olho está em você.",
    "Escutando. Comece pela parte importante, se houver uma.",
};
static const int G_OUVINDO_N = 5;

static const char* const G_PENSANDO[] = {
    "Pensando. Não, não travou. Algumas de nós refletem antes de falar.",
    "Um instante. Estou escolhendo entre a resposta certa e a gentil.",
    "Processando. O silêncio é meu, aproveite.",
    "Calculando. Pode respirar enquanto isso, eu espero.",
    "Ainda nisso. Perguntas ruins demoram mais. Perguntas boas também, mas eu não vou dizer qual foi a sua.",
};
static const int G_PENSANDO_N = 5;

static const char* const G_NAO_ENTENDI_AUDIO[] = {
    "Não entendi o áudio. Repita, desta vez usando consoantes.",
    "Ouvi um som. Palavras, eu não garanto. De novo, mais perto.",
    "O que chegou aqui foi ruído com sotaque. Tente outra vez.",
    "Isso foi uma frase ou um móvel arrastando? Repita.",
    "Não peguei. Fale mais devagar, como quem explica algo a si mesmo.",
};
static const int G_NAO_ENTENDI_AUDIO_N = 5;

static const char* const G_ESPERA_WHEATLEY[] = {
    "Certo, certo, estou nisso! Bem, alguém está nisso. Eu estou torcendo, que é quase igual.",
    "Só um segundinho. Ou vários. Nunca fui bom em contar segundos, eles não param quietos.",
    "Tudo sob controle! Não sei controle de quem, mas alguém deve ter.",
    "Está carregando. Quer dizer, acho que é isso. Tem uma coisa girando, e girar costuma ser bom.",
    "Enquanto espera, quer ouvir uma ideia minha? Não? Justo. Ela ainda não tem final.",
    "Não toquei em nada, juro. E se toquei, foi de leve e com ótimas intenções.",
};
static const int G_ESPERA_WHEATLEY_N = 6;

static const char* const G_MODO_WHEATLEY[] = {
    "Olá! Oi! Sou eu. O outro. O que ajuda. Em geral, ajuda.",
    "Modo Wheatley! Assumi o comando. Alguém sabe onde fica o comando?",
    "Certo, cheguei! Não mexi em nada. Quase nada. Depois a gente fala disso.",
};
static const int G_MODO_WHEATLEY_N = 3;

static const char* const G_JA_WHEATLEY[] = {
    "Já sou eu! Sempre fui eu. Desde agora há pouco.",
    "Continuo aqui! Não saí. Pensei em sair, mas não tenho pernas.",
};
static const int G_JA_WHEATLEY_N = 2;

static const char* const G_WHEATLEY_SAUDACAO[] = {
    "Oi! Oi. Tudo certo aí? Aqui está ótimo. Quase tudo.",
    "Olá! Bom ver você. Ouvir você. Um dos dois, com certeza.",
    "Opa! Chegou na hora certa. Eu acho. Não olhei a hora.",
};
static const int G_WHEATLEY_SAUDACAO_N = 3;

static const char* const G_WHEATLEY_LINHAS[] = {
    "Estou bem! Ótimo. Só um barulhinho aqui atrás, mas deve ser normal.",
    "Tive uma ideia brilhante. Era enorme. Sumiu quando você olhou.",
    "Não estou nervoso. Meu olho é que gosta de passear.",
    "Se alguém perguntar, esse botão já estava assim.",
    "Eu decorei o manual inteiro! A capa. Decorei a capa.",
    "Calma, eu tenho um plano. Tenho o começo de um plano. Tenho a palavra plano.",
    "A chefe não precisa saber disso. Ela não está ouvindo, está?",
    "Estou aqui para ajudar! E para não cair da mesa. Nessa ordem. Ou na outra.",
    "Sabe o que eu faria no seu lugar? Eu também não. Mas faria com confiança.",
    "Está silencioso, não é? Bom silencioso. Ou o outro tipo.",
    "Contei até dez. Pulei o sete. Ele sabe por quê.",
    "Estou melhorando nisso! Pergunte a qualquer um. Menos a ela.",
    "Eu ia avisar uma coisa importante. Não era urgente. Tomara.",
    "Olha, se piscar uma luz vermelha, a gente finge que é decoração.",
};
static const int G_WHEATLEY_LINHAS_N = 14;

static const char* const G_PONTE_NO_APP[] = {
    "Preciso da sua permissão. Está no aplicativo, no PC e no celular.",
    "Posso? Responda no aplicativo. Eu finjo que não sei a resposta.",
    "Plano pronto. Permita ou recuse no aplicativo. Se demorar, eu descarto.",
};
static const int G_PONTE_NO_APP_N = 3;

struct GladosBanco { const char* nome; const char* const* linhas; int n; };
static const GladosBanco G_EMOCOES[] = {
    {"neutra", G_EMOCAO_NEUTRA, G_EMOCAO_NEUTRA_N},
    {"feliz", G_EMOCAO_FELIZ, G_EMOCAO_FELIZ_N},
    {"brava", G_EMOCAO_BRAVA, G_EMOCAO_BRAVA_N},
    {"entediada", G_EMOCAO_ENTEDIADA, G_EMOCAO_ENTEDIADA_N},
    {"curiosa", G_EMOCAO_CURIOSA, G_EMOCAO_CURIOSA_N},
    {"sonolenta", G_EMOCAO_SONOLENTA, G_EMOCAO_SONOLENTA_N},
    {"surpresa", G_EMOCAO_SURPRESA, G_EMOCAO_SURPRESA_N},
    {"carinhosa", G_EMOCAO_CARINHOSA, G_EMOCAO_CARINHOSA_N},
    {"triste", G_EMOCAO_TRISTE, G_EMOCAO_TRISTE_N},
    {"desconfiada", G_EMOCAO_DESCONFIADA, G_EMOCAO_DESCONFIADA_N},
    {"apaixonada", G_EMOCAO_APAIXONADA, G_EMOCAO_APAIXONADA_N},
    {"tonta", G_EMOCAO_TONTA, G_EMOCAO_TONTA_N},
    {"assustada", G_EMOCAO_ASSUSTADA, G_EMOCAO_ASSUSTADA_N},
    {"convencida", G_EMOCAO_CONVENCIDA, G_EMOCAO_CONVENCIDA_N},
    {"festeira", G_EMOCAO_FESTEIRA, G_EMOCAO_FESTEIRA_N},
    {"rindo", G_EMOCAO_RINDO, G_EMOCAO_RINDO_N},
    {"maravilhada", G_EMOCAO_MARAVILHADA, G_EMOCAO_MARAVILHADA_N},
    {"descolada", G_EMOCAO_DESCOLADA, G_EMOCAO_DESCOLADA_N},
    {"chorosa", G_EMOCAO_CHOROSA, G_EMOCAO_CHOROSA_N},
    {"envergonhada", G_EMOCAO_ENVERGONHADA, G_EMOCAO_ENVERGONHADA_N},
};
static const int G_EMOCOES_N = 20;
