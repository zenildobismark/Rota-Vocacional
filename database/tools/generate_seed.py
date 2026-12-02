#!/usr/bin/env python3
"""
Gerador OPCIONAL dos arquivos database/seeds/*.sql.

Os arquivos .sql gerados ja estao versionados no repositorio: voce NAO precisa
de Python para rodar a aplicacao. Este script existe para facilitar a manutencao
do conteudo (perguntas, pesos, profissoes) em um formato compacto.

Uso:  python database/tools/generate_seed.py
"""
import json
import os

OUT = os.path.join(os.path.dirname(__file__), "..", "seeds")


def q(s):
    return "'" + s.replace("\\", "\\\\").replace("'", "''") + "'"


# --------------------------------------------------------------------------
# Caracteristicas (interesses e habilidades)
# --------------------------------------------------------------------------
TRAITS = {
    "TEC": ("tecnologia", "Afinidade com tecnologia", "interesse", "Gosto por computadores, aplicativos, automação e novas tecnologias."),
    "CRI": ("criatividade", "Criatividade", "habilidade", "Facilidade para criar ideias, formas, textos e soluções originais."),
    "COM": ("comunicacao", "Comunicação", "habilidade", "Clareza para explicar, argumentar, escrever e se expressar."),
    "LID": ("lideranca", "Liderança", "habilidade", "Disposição para coordenar pessoas, decidir e assumir responsabilidades."),
    "LOG": ("raciocinio-logico", "Raciocínio lógico", "habilidade", "Capacidade de analisar problemas, encontrar padrões e raciocinar passo a passo."),
    "INV": ("investigacao", "Investigação", "interesse", "Curiosidade para pesquisar, testar hipóteses e descobrir como as coisas funcionam."),
    "PRA": ("atividades-praticas", "Atividades práticas", "interesse", "Preferência por colocar a mão na massa: construir, consertar e executar."),
    "EQU": ("trabalho-em-equipe", "Trabalho em equipe", "habilidade", "Facilidade para colaborar, dividir tarefas e construir resultados em grupo."),
    "EMP": ("empatia-cuidado", "Empatia e cuidado com pessoas", "interesse", "Interesse em ouvir, acolher, ensinar e ajudar as pessoas."),
    "NEG": ("organizacao-negocios", "Organização e negócios", "interesse", "Interesse por planejamento, finanças, gestão e processos."),
}

# --------------------------------------------------------------------------
# Areas profissionais e perfil (peso 1-5 de cada caracteristica na area)
# --------------------------------------------------------------------------
AREAS = {
    "tecnologia": ("Tecnologia e Computação", "Criação de sistemas, análise de dados, redes e segurança digital.", "💻", "#4A6CF7",
                   {"TEC": 5, "LOG": 5, "INV": 3, "CRI": 2, "EQU": 2, "PRA": 1}),
    "saude": ("Saúde e Bem-estar", "Cuidado com a saúde física e mental das pessoas e promoção da qualidade de vida.", "🩺", "#E0527A",
              {"EMP": 5, "INV": 4, "PRA": 3, "EQU": 3, "COM": 2, "LOG": 2}),
    "educacao": ("Educação e Ciências Humanas", "Ensino, desenvolvimento humano, acolhimento social e compreensão da sociedade.", "📚", "#E39B2D",
                 {"COM": 5, "EMP": 4, "CRI": 3, "LID": 2, "EQU": 2, "INV": 2}),
    "artes-comunicacao": ("Artes, Design e Comunicação", "Criação visual, narrativa, mídia, publicidade e expressão cultural.", "🎨", "#9B5DE5",
                          {"CRI": 5, "COM": 4, "TEC": 2, "EQU": 2}),
    "negocios": ("Negócios, Gestão e Finanças", "Administração de organizações, finanças, empreendedorismo e mercado.", "📊", "#2A9D8F",
                 {"NEG": 5, "LID": 5, "COM": 3, "LOG": 3, "EQU": 2}),
    "engenharia": ("Engenharia e Construção", "Projeto, construção e otimização de estruturas, máquinas e sistemas.", "🏗️", "#5C6B7A",
                   {"PRA": 5, "LOG": 5, "TEC": 3, "INV": 2, "EQU": 2, "CRI": 2}),
    "ciencias": ("Ciências e Pesquisa", "Investigação científica sobre a natureza, a matéria, a vida e os dados.", "🔬", "#3BA3D0",
                 {"INV": 5, "LOG": 4, "PRA": 2, "TEC": 2, "COM": 1}),
    "direito-servico-publico": ("Direito e Serviço Público", "Defesa de direitos, justiça, gestão pública e políticas para a sociedade.", "⚖️", "#7A5C99",
                                {"COM": 5, "LID": 3, "NEG": 3, "LOG": 3, "EMP": 2, "INV": 2}),
}

# --------------------------------------------------------------------------
# Questionario: (step, titulo, descricao) e perguntas
# Cada alternativa: (texto, {caracteristica: peso 1-3})
# --------------------------------------------------------------------------
STEPS = {
    1: ("Interesses pessoais", "O que desperta a sua curiosidade?"),
    2: ("Atividades preferidas", "O que você gosta de fazer na prática?"),
    3: ("Habilidades percebidas", "Em que você acredita ser bom?"),
    4: ("Trabalho com pessoas", "Como você se relaciona ao trabalhar com outras pessoas?"),
    5: ("Ambiente e propósito", "Onde e para quê você quer atuar?"),
}

QUESTIONS = [
    (1, "Em um tempo livre, qual atividade mais te atrai?", [
        ("Montar, consertar ou desmontar objetos para entender como funcionam", {"PRA": 3, "LOG": 1}),
        ("Desenhar, escrever, gravar vídeos ou criar algo novo", {"CRI": 3, "COM": 1}),
        ("Ler ou assistir conteúdos para entender como o mundo funciona", {"INV": 3, "LOG": 1}),
        ("Conversar com amigos e ajudar alguém com um problema", {"EMP": 3, "COM": 1})]),
    (1, "Que tipo de assunto você acompanharia sem se cansar?", [
        ("Novas tecnologias, aplicativos, jogos e inteligência artificial", {"TEC": 3, "LOG": 1}),
        ("Negócios, dinheiro, empreendedorismo e mercado", {"NEG": 3, "LID": 1}),
        ("Saúde, corpo humano e bem-estar das pessoas", {"EMP": 2, "INV": 2}),
        ("Arte, moda, música, cinema e cultura", {"CRI": 3, "COM": 1})]),
    (1, "Qual destas notícias você leria primeiro?", [
        ("Descoberta científica que muda o que sabemos sobre a natureza", {"INV": 3}),
        ("Nova lei ou decisão que afeta a vida da comunidade", {"LID": 2, "COM": 2}),
        ("Projeto de uma grande obra, máquina ou veículo inovador", {"PRA": 2, "LOG": 2}),
        ("Iniciativa social que transformou a vida de uma escola ou bairro", {"EMP": 2, "EQU": 2})]),
    (2, "Em um trabalho em grupo na escola ou faculdade, você costuma…", [
        ("Organizar as tarefas e garantir que o grupo cumpra os prazos", {"LID": 3, "NEG": 1}),
        ("Pesquisar e reunir dados para embasar o trabalho", {"INV": 3, "LOG": 1}),
        ("Criar a parte visual ou a apresentação", {"CRI": 3, "COM": 1}),
        ("Apoiar os colegas e manter o clima do grupo harmonioso", {"EQU": 3, "EMP": 1})]),
    (2, "Qual tarefa parece mais interessante para você?", [
        ("Resolver um problema difícil de lógica ou matemática", {"LOG": 3, "TEC": 1}),
        ("Cuidar de alguém que precisa de atenção ou orientação", {"EMP": 3}),
        ("Construir ou reparar algo com as próprias mãos", {"PRA": 3}),
        ("Convencer pessoas de uma ideia com um bom argumento", {"COM": 3, "LID": 1})]),
    (2, "Em um dia ideal de trabalho, você passaria mais tempo…", [
        ("Diante de um computador, criando ou organizando sistemas", {"TEC": 3, "LOG": 1}),
        ("Em campo, laboratório ou oficina, executando atividades práticas", {"PRA": 2, "INV": 2}),
        ("Em reuniões, negociando e tomando decisões", {"LID": 2, "NEG": 2}),
        ("Atendendo ou ensinando pessoas", {"EMP": 2, "COM": 2})]),
    (3, "Seus amigos costumam dizer que você é bom em…", [
        ("Explicar as coisas de forma clara para todo mundo entender", {"COM": 3}),
        ("Encontrar a solução lógica quando algo dá errado", {"LOG": 3, "TEC": 1}),
        ("Ter ideias originais e diferentes", {"CRI": 3}),
        ("Ouvir com atenção e entender como os outros se sentem", {"EMP": 3})]),
    (3, "Diante de um problema novo, a sua primeira reação é…", [
        ("Investigar a causa antes de agir", {"INV": 3, "LOG": 1}),
        ("Dividir o problema em etapas e seguir um passo a passo", {"LOG": 2, "NEG": 2}),
        ("Testar na prática até funcionar", {"PRA": 3}),
        ("Chamar as pessoas certas e coordenar uma solução em conjunto", {"LID": 2, "EQU": 2})]),
    (3, "Qual destas habilidades você mais gostaria de desenvolver?", [
        ("Programar e automatizar tarefas", {"TEC": 3, "LOG": 1}),
        ("Liderar equipes e inspirar pessoas", {"LID": 3, "COM": 1}),
        ("Planejar finanças e fazer negócios crescerem", {"NEG": 3, "LOG": 1}),
        ("Criar projetos visuais, textos ou músicas", {"CRI": 3, "COM": 1})]),
    (4, "Como você prefere trabalhar?", [
        ("Em equipe, trocando ideias o tempo todo", {"EQU": 3, "COM": 1}),
        ("De forma independente, com autonomia para decidir como fazer", {"INV": 2, "LOG": 1}),
        ("Coordenando uma equipe e respondendo pelos resultados", {"LID": 3, "NEG": 1}),
        ("Atendendo diretamente o público", {"EMP": 2, "COM": 2})]),
    (4, "Quando alguém do grupo está com dificuldade, você…", [
        ("Ajuda diretamente e acompanha de perto até a pessoa se sentir melhor", {"EMP": 3, "EQU": 1}),
        ("Reorganiza as tarefas para que o grupo continue avançando", {"LID": 2, "NEG": 2}),
        ("Explica o conteúdo ou o processo passo a passo", {"COM": 2, "LOG": 1, "EQU": 1}),
        ("Busca uma solução técnica que facilite o trabalho de todos", {"TEC": 2, "PRA": 2})]),
    (4, "Falar em público ou apresentar ideias para um grupo é algo que…", [
        ("Gosto muito e me sinto à vontade", {"COM": 3, "LID": 1}),
        ("Faço quando preciso, mas prefiro trabalhar nos bastidores", {"INV": 1, "TEC": 1, "LOG": 1}),
        ("Gosto de fazer de forma criativa, com imagens ou histórias", {"CRI": 2, "COM": 2}),
        ("Prefiro conversar em pequenos grupos ou individualmente", {"EMP": 2, "EQU": 2})]),
    (5, "Que tipo de impacto você gostaria de causar?", [
        ("Melhorar a saúde e a qualidade de vida das pessoas", {"EMP": 3, "INV": 1}),
        ("Criar soluções tecnológicas usadas por muita gente", {"TEC": 3, "CRI": 1}),
        ("Ajudar pessoas a aprender e a crescer", {"EMP": 2, "COM": 2}),
        ("Fazer organizações e negócios prosperarem", {"NEG": 3, "LID": 1})]),
    (5, "Qual ambiente de trabalho combina mais com você?", [
        ("Laboratório, centro de pesquisa ou universidade", {"INV": 3, "LOG": 1}),
        ("Canteiro de obras, indústria ou oficina", {"PRA": 3, "EQU": 1}),
        ("Estúdio, agência ou outro ambiente criativo", {"CRI": 3, "EQU": 1}),
        ("Escritório ou órgão público, com regras e processos bem definidos", {"NEG": 2, "LOG": 1, "COM": 1})]),
    (5, "Em uma carreira, o que seria mais importante para você?", [
        ("Descobrir coisas novas e resolver problemas complexos", {"INV": 2, "LOG": 2}),
        ("Ter liberdade para criar e me expressar", {"CRI": 3}),
        ("Ser reconhecido como líder e crescer em cargos", {"LID": 3, "NEG": 1}),
        ("Ver resultados concretos do meu trabalho na vida das pessoas", {"PRA": 2, "EMP": 2})]),
]

# --------------------------------------------------------------------------
# Profissoes: slug, nome, area, descricao, atividades, habilidades, formacao,
#             possibilidades de atuacao, areas relacionadas
# --------------------------------------------------------------------------
PROFESSIONS = [
    ("desenvolvedor-software", "Desenvolvedor(a) de Software", "tecnologia",
     "Projeta, escreve e mantém programas, aplicativos e sistemas que resolvem problemas de pessoas e empresas.",
     ["Programar e testar sistemas", "Levantar necessidades com clientes e equipes", "Corrigir falhas e melhorar o desempenho", "Documentar e manter o código"],
     ["Raciocínio lógico", "Resolução de problemas", "Aprendizado contínuo", "Trabalho em equipe"],
     "Cursos superiores em Ciência da Computação, Engenharia de Software, Análise e Desenvolvimento de Sistemas; cursos técnicos e autodidatismo também são comuns.",
     ["Empresas de tecnologia e startups", "Bancos e indústrias", "Trabalho remoto ou freelancer"], ["engenharia"]),
    ("analista-de-dados", "Analista de Dados", "tecnologia",
     "Coleta, organiza e interpreta dados para apoiar decisões, mostrando padrões em relatórios e painéis.",
     ["Limpar e organizar bases de dados", "Construir painéis e relatórios", "Aplicar estatística e modelos simples", "Apresentar conclusões para gestores"],
     ["Raciocínio lógico", "Estatística básica", "Comunicação de resultados", "Curiosidade investigativa"],
     "Estatística, Ciência da Computação, Sistemas de Informação, Matemática, Engenharias ou Administração com especialização em dados.",
     ["Varejo, bancos e saúde", "Órgãos públicos", "Consultorias e institutos de pesquisa"], ["ciencias", "negocios"]),
    ("analista-seguranca-informacao", "Analista de Segurança da Informação", "tecnologia",
     "Protege sistemas, redes e dados de uma organização contra invasões, vazamentos e fraudes.",
     ["Monitorar ameaças e incidentes", "Testar vulnerabilidades dos sistemas", "Definir políticas de acesso e proteção", "Treinar equipes em boas práticas"],
     ["Atenção a detalhes", "Raciocínio lógico", "Ética profissional", "Conhecimento de redes"],
     "Segurança da Informação, Redes de Computadores, Ciência da Computação ou cursos técnicos com certificações da área.",
     ["Bancos e seguradoras", "Empresas de tecnologia", "Órgãos públicos e consultorias"], ["direito-servico-publico"]),

    ("medico", "Médico(a)", "saude",
     "Previne, diagnostica e trata doenças, acompanhando pacientes e orientando hábitos de vida.",
     ["Atender e examinar pacientes", "Solicitar e interpretar exames", "Prescrever tratamentos", "Atuar em prevenção e saúde coletiva"],
     ["Empatia", "Raciocínio clínico", "Tomada de decisão sob pressão", "Estudo contínuo"],
     "Graduação em Medicina (6 anos), seguida de residência médica para especialização.",
     ["Hospitais, clínicas e UBS", "Consultório próprio", "Pesquisa e docência"], ["ciencias"]),
    ("enfermeiro", "Enfermeiro(a)", "saude",
     "Cuida de pacientes de forma contínua, coordena equipes de enfermagem e promove ações de prevenção.",
     ["Realizar procedimentos e acompanhar pacientes", "Administrar medicamentos conforme prescrição", "Coordenar técnicos de enfermagem", "Orientar famílias e comunidades"],
     ["Empatia", "Atenção e responsabilidade", "Trabalho em equipe", "Agilidade"],
     "Graduação em Enfermagem (bacharelado) e registro no COREN.",
     ["Hospitais e UPAs", "Saúde da família", "Home care e gestão em saúde"], ["educacao"]),
    ("psicologo", "Psicólogo(a)", "saude",
     "Estuda o comportamento humano e acompanha pessoas e grupos em processos de desenvolvimento e cuidado emocional.",
     ["Realizar atendimentos e avaliações", "Elaborar planos de acompanhamento", "Atuar em escolas, empresas e serviços públicos", "Produzir relatórios e estudos"],
     ["Escuta ativa", "Empatia", "Ética e sigilo", "Capacidade de observação"],
     "Graduação em Psicologia e registro no CRP; especializações são comuns.",
     ["Clínica e consultório", "Escolas, empresas e CRAS/CAPS", "Pesquisa e docência"], ["educacao", "ciencias"]),

    ("professor-educacao-basica", "Professor(a) da Educação Básica", "educacao",
     "Planeja e conduz o ensino de crianças, jovens ou adultos, ajudando-os a aprender e a se desenvolver.",
     ["Planejar aulas e atividades", "Avaliar e acompanhar a aprendizagem", "Dialogar com famílias e equipe escolar", "Criar projetos educativos"],
     ["Comunicação", "Paciência e empatia", "Criatividade", "Organização"],
     "Licenciatura na disciplina de interesse ou Pedagogia (educação infantil e anos iniciais).",
     ["Escolas públicas e privadas", "Educação de jovens e adultos", "Projetos sociais e educação online"], ["artes-comunicacao"]),
    ("pedagogo", "Pedagogo(a)", "educacao",
     "Atua no planejamento e na coordenação de processos educativos dentro e fora da escola.",
     ["Coordenar o trabalho pedagógico", "Apoiar professores e estudantes", "Elaborar materiais e projetos", "Atuar em treinamento e educação corporativa"],
     ["Comunicação", "Escuta", "Planejamento", "Liderança colaborativa"],
     "Graduação em Pedagogia, com especializações em gestão escolar ou psicopedagogia.",
     ["Escolas e secretarias de educação", "Empresas (treinamento)", "ONGs e hospitais"], ["saude", "negocios"]),
    ("assistente-social", "Assistente Social", "educacao",
     "Atua na garantia de direitos e no acompanhamento de pessoas e famílias em situação de vulnerabilidade.",
     ["Atender famílias e indivíduos", "Encaminhar para serviços e benefícios", "Elaborar diagnósticos sociais", "Participar de políticas públicas"],
     ["Empatia", "Comunicação", "Visão crítica da sociedade", "Ética"],
     "Graduação em Serviço Social e registro no CRESS.",
     ["CRAS, CREAS e hospitais", "Empresas e ONGs", "Órgãos de justiça"], ["saude", "direito-servico-publico"]),

    ("designer-interfaces", "Designer Gráfico e de Interfaces (UX/UI)", "artes-comunicacao",
     "Cria identidades visuais, peças gráficas e interfaces de aplicativos e sites pensando na experiência de quem usa.",
     ["Criar layouts e identidades visuais", "Prototipar telas e testar com usuários", "Definir padrões visuais", "Trabalhar junto a desenvolvedores e redatores"],
     ["Criatividade", "Senso estético", "Empatia com o usuário", "Domínio de ferramentas de design"],
     "Design Gráfico, Design Digital, Comunicação Visual; cursos livres e portfólio têm grande peso.",
     ["Agências e estúdios", "Empresas de tecnologia", "Freelancer e negócio próprio"], ["tecnologia"]),
    ("jornalista", "Jornalista", "artes-comunicacao",
     "Apura, escreve e divulga informações em jornais, sites, rádio, TV e redes digitais.",
     ["Pesquisar e entrevistar fontes", "Redigir matérias e roteiros", "Checar informações", "Produzir conteúdo multimídia"],
     ["Comunicação escrita e oral", "Curiosidade", "Ética e apuração", "Agilidade"],
     "Graduação em Jornalismo ou Comunicação Social.",
     ["Veículos de imprensa", "Assessoria de comunicação", "Produção de conteúdo e podcasts"], ["direito-servico-publico", "educacao"]),
    ("publicitario", "Publicitário(a)", "artes-comunicacao",
     "Cria e planeja campanhas que comunicam marcas, produtos e ideias para públicos específicos.",
     ["Desenvolver conceitos criativos", "Planejar campanhas e mídias", "Redigir textos publicitários", "Analisar resultados das ações"],
     ["Criatividade", "Comunicação", "Visão de mercado", "Trabalho em equipe"],
     "Graduação em Publicidade e Propaganda ou Comunicação Social.",
     ["Agências", "Departamentos de marketing", "Produtoras e criação independente"], ["negocios"]),

    ("administrador", "Administrador(a)", "negocios",
     "Planeja, organiza e lidera recursos e pessoas para que empresas e instituições alcancem seus objetivos.",
     ["Planejar metas e processos", "Gerenciar equipes e orçamentos", "Analisar indicadores de desempenho", "Negociar com clientes e fornecedores"],
     ["Liderança", "Organização", "Visão estratégica", "Comunicação"],
     "Graduação em Administração (ou tecnólogos em Gestão), com MBA como complemento comum.",
     ["Empresas de qualquer porte", "Órgãos públicos", "Empreendedorismo e consultoria"], ["direito-servico-publico"]),
    ("contador", "Contador(a)", "negocios",
     "Registra e analisa a situação financeira e tributária de empresas e pessoas, garantindo conformidade com a lei.",
     ["Fazer a escrituração contábil", "Apurar impostos e obrigações", "Elaborar demonstrações financeiras", "Orientar decisões financeiras"],
     ["Atenção a detalhes", "Raciocínio lógico", "Organização", "Ética"],
     "Graduação em Ciências Contábeis e registro no CRC.",
     ["Escritórios de contabilidade", "Departamentos financeiros", "Auditoria e perícia"], ["direito-servico-publico", "tecnologia"]),
    ("analista-marketing-digital", "Analista de Marketing Digital", "negocios",
     "Planeja e mede ações de divulgação e relacionamento com clientes em ambientes digitais.",
     ["Gerenciar campanhas e redes sociais", "Analisar métricas de resultado", "Produzir e otimizar conteúdo", "Testar estratégias de conversão"],
     ["Análise de dados", "Criatividade", "Comunicação", "Visão de negócio"],
     "Marketing, Publicidade, Administração, Comunicação ou cursos livres e certificações da área.",
     ["Agências e e-commerces", "Empresas de todos os setores", "Freelancer"], ["artes-comunicacao", "tecnologia"]),

    ("engenheiro-civil", "Engenheiro(a) Civil", "engenharia",
     "Projeta e acompanha a construção de edifícios, estradas, pontes e obras de saneamento.",
     ["Elaborar projetos estruturais", "Orçar e planejar obras", "Fiscalizar a execução no canteiro", "Garantir segurança e qualidade"],
     ["Raciocínio lógico e matemático", "Liderança de equipes", "Planejamento", "Responsabilidade técnica"],
     "Graduação em Engenharia Civil (5 anos) e registro no CREA.",
     ["Construtoras", "Órgãos públicos", "Consultoria e projetos"], ["negocios"]),
    ("engenheiro-eletricista", "Engenheiro(a) Eletricista", "engenharia",
     "Projeta e mantém sistemas de geração, distribuição e uso de energia elétrica e automação.",
     ["Projetar instalações e sistemas elétricos", "Fazer manutenção e testes", "Estudar eficiência energética", "Supervisionar equipes técnicas"],
     ["Raciocínio lógico", "Atenção à segurança", "Resolução de problemas", "Trabalho em equipe"],
     "Graduação em Engenharia Elétrica (5 anos) e registro no CREA.",
     ["Concessionárias de energia", "Indústrias", "Energias renováveis e automação"], ["tecnologia"]),
    ("arquiteto-urbanista", "Arquiteto(a) e Urbanista", "engenharia",
     "Projeta edificações e espaços urbanos unindo função, estética e sustentabilidade.",
     ["Desenvolver projetos arquitetônicos", "Fazer desenhos técnicos e maquetes", "Acompanhar obras", "Planejar espaços públicos"],
     ["Criatividade", "Noção espacial", "Desenho técnico", "Comunicação com clientes"],
     "Graduação em Arquitetura e Urbanismo (5 anos) e registro no CAU.",
     ["Escritórios de arquitetura", "Prefeituras e órgãos de planejamento", "Construtoras e consultorias"], ["artes-comunicacao"]),

    ("biologo", "Biólogo(a)", "ciencias",
     "Estuda os seres vivos e suas relações com o ambiente, em pesquisas, conservação, saúde e biotecnologia.",
     ["Coletar amostras e fazer experimentos", "Analisar dados de campo e laboratório", "Elaborar laudos e estudos ambientais", "Divulgar conhecimento científico"],
     ["Curiosidade", "Método científico", "Observação", "Trabalho de campo"],
     "Bacharelado em Ciências Biológicas; mestrado e doutorado para carreira em pesquisa.",
     ["Universidades e institutos de pesquisa", "Consultorias ambientais", "Laboratórios e indústria"], ["saude"]),
    ("quimico", "Químico(a)", "ciencias",
     "Estuda a composição e as transformações da matéria e aplica esse conhecimento em produtos e processos.",
     ["Realizar análises e ensaios", "Desenvolver novos materiais e produtos", "Controlar a qualidade de processos", "Garantir segurança em laboratório"],
     ["Rigor científico", "Raciocínio lógico", "Atenção a detalhes", "Cuidado com segurança"],
     "Bacharelado em Química ou Química Industrial; licenciatura para atuar no ensino.",
     ["Indústrias", "Laboratórios de análise", "Pesquisa e docência"], ["engenharia"]),
    ("estatistico", "Estatístico(a)", "ciencias",
     "Usa métodos matemáticos para planejar pesquisas, analisar dados e medir incertezas.",
     ["Planejar amostras e experimentos", "Modelar dados", "Interpretar resultados", "Elaborar relatórios técnicos"],
     ["Raciocínio matemático", "Programação", "Comunicação de resultados", "Rigor"],
     "Bacharelado em Estatística; Matemática ou Ciência de Dados também são caminhos.",
     ["Institutos de pesquisa e censos", "Bancos e seguradoras", "Saúde e tecnologia"], ["tecnologia", "negocios"]),

    ("advogado", "Advogado(a)", "direito-servico-publico",
     "Orienta e representa pessoas e organizações em questões jurídicas, dentro e fora dos tribunais.",
     ["Analisar leis e casos", "Elaborar peças e contratos", "Negociar acordos", "Representar clientes em audiências"],
     ["Comunicação e argumentação", "Leitura e análise crítica", "Ética", "Organização"],
     "Bacharelado em Direito (5 anos) e aprovação no exame da OAB.",
     ["Escritórios e advocacia própria", "Departamentos jurídicos", "Concursos públicos (magistratura, promotoria etc.)"], ["negocios"]),
    ("servidor-publico-administrativo", "Servidor(a) Público(a) Administrativo(a)", "direito-servico-publico",
     "Atua na execução de serviços e processos de órgãos públicos, ingressando por concurso.",
     ["Analisar e instruir processos", "Atender cidadãos", "Gerenciar documentos e orçamentos", "Apoiar a implementação de políticas"],
     ["Organização", "Responsabilidade", "Comunicação", "Conhecimento da legislação"],
     "Exigência varia por cargo: ensino médio, técnico ou superior; ingresso por concurso público.",
     ["Prefeituras, estados e União", "Tribunais e autarquias", "Universidades públicas"], ["negocios"]),
    ("analista-politicas-publicas", "Analista de Políticas Públicas", "direito-servico-publico",
     "Estuda problemas sociais e avalia ou propõe programas de governo, com base em dados e leis.",
     ["Pesquisar e analisar dados sociais", "Avaliar programas públicos", "Escrever relatórios e propostas", "Dialogar com gestores e comunidades"],
     ["Análise crítica", "Comunicação escrita", "Raciocínio lógico", "Visão de sociedade"],
     "Gestão Pública, Ciências Sociais, Economia, Direito, Administração ou áreas afins, com pós-graduação.",
     ["Governos e órgãos de planejamento", "Institutos de pesquisa e think tanks", "ONGs e organismos internacionais"], ["ciencias", "educacao"]),
]


def write(name, lines):
    with open(os.path.join(OUT, name), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def main():
    os.makedirs(OUT, exist_ok=True)

    # ---- 001: areas, caracteristicas e perfis ----
    L = ["-- Rota Vocacional - seed 001: areas profissionais, caracteristicas e perfis das areas",
         "-- Gerado por database/tools/generate_seed.py (conteudo UTF-8).", "SET NAMES utf8mb4;", ""]
    for code, (slug, name, kind, desc) in TRAITS.items():
        L.append(f"INSERT INTO traits (slug, name, kind, description) VALUES ({q(slug)}, {q(name)}, {q(kind)}, {q(desc)});")
    L.append("")
    for i, (slug, (name, desc, icon, color, prof)) in enumerate(AREAS.items(), 1):
        L.append(f"INSERT INTO professional_areas (slug, name, description, icon, color, display_order) VALUES ({q(slug)}, {q(name)}, {q(desc)}, {q(icon)}, {q(color)}, {i});")
    L.append("")
    for slug, (_, _, _, _, prof) in AREAS.items():
        for tcode, w in prof.items():
            L.append(f"INSERT INTO area_traits (area_id, trait_id, weight) SELECT a.id, t.id, {w} FROM professional_areas a JOIN traits t ON t.slug = {q(TRAITS[tcode][0])} WHERE a.slug = {q(slug)};")
    write("001_areas_e_caracteristicas.sql", L)

    # ---- 002: questionario ----
    L = ["-- Rota Vocacional - seed 002: questionario vocacional v1 (perguntas, alternativas e pesos)",
         "-- Gerado por database/tools/generate_seed.py.", "SET NAMES utf8mb4;", "",
         "INSERT INTO questionnaires (code, title, description, version, is_active) VALUES "
         "('vocacional-v1', 'Questionário Vocacional', 'Descubra seus interesses e afinidades profissionais em 15 perguntas rápidas.', 1, 1);",
         "SET @qid = (SELECT id FROM questionnaires WHERE code = 'vocacional-v1');", ""]
    orders = {}
    for n, (step, text, options) in enumerate(QUESTIONS, 1):
        code = f"Q{n:02d}"
        orders[step] = orders.get(step, 0) + 1
        st, sd = STEPS[step]
        L.append(f"INSERT INTO questions (questionnaire_id, code, step_number, step_title, step_description, text, display_order) VALUES (@qid, {q(code)}, {step}, {q(st)}, {q(sd)}, {q(text)}, {n});")
        for k, (label, weights) in enumerate(options):
            oc = "ABCD"[k]
            L.append(f"INSERT INTO question_options (question_id, code, label, display_order) SELECT id, {q(oc)}, {q(label)}, {k + 1} FROM questions WHERE questionnaire_id = @qid AND code = {q(code)};")
            for tcode, w in weights.items():
                L.append(f"INSERT INTO option_traits (option_id, trait_id, weight) SELECT o.id, t.id, {w} FROM question_options o JOIN questions qq ON qq.id = o.question_id JOIN traits t ON t.slug = {q(TRAITS[tcode][0])} WHERE qq.questionnaire_id = @qid AND qq.code = {q(code)} AND o.code = {q(oc)};")
        L.append("")
    write("002_questionario_v1.sql", L)

    # ---- 003: profissoes ----
    L = ["-- Rota Vocacional - seed 003: catalogo de profissoes", "-- Gerado por database/tools/generate_seed.py.", "SET NAMES utf8mb4;", ""]
    for slug, name, area, desc, acts, skills, edu, jobs, related in PROFESSIONS:
        J = lambda v: q(json.dumps(v, ensure_ascii=False))
        L.append(f"INSERT INTO professions (slug, name, description, area_id, activities, skills, education, work_possibilities) "
                 f"SELECT {q(slug)}, {q(name)}, {q(desc)}, a.id, {J(acts)}, {J(skills)}, {q(edu)}, {J(jobs)} FROM professional_areas a WHERE a.slug = {q(area)};")
        for r in related:
            L.append(f"INSERT INTO profession_related_areas (profession_id, area_id) SELECT p.id, a.id FROM professions p JOIN professional_areas a ON a.slug = {q(r)} WHERE p.slug = {q(slug)};")
    write("003_profissoes.sql", L)

    # ---- seed_all.sql ----
    parts = ["001_areas_e_caracteristicas.sql", "002_questionario_v1.sql", "003_profissoes.sql"]
    L = ["-- Rota Vocacional - todos os dados iniciais (execute DEPOIS de schema.sql).", "USE rota_vocacional;", "SET NAMES utf8mb4;", ""]
    for p in parts:
        with open(os.path.join(OUT, p), encoding="utf-8") as f:
            L.append(f.read().replace("SET NAMES utf8mb4;\n", ""))
    L.append("INSERT INTO schema_migrations (version, description) VALUES ('S001', 'Dados iniciais (seeds 001-003)');")
    write("seed_all.sql", L)
    print("Seeds gerados em", os.path.abspath(OUT))


if __name__ == "__main__":
    main()
