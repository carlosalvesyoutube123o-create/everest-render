# Guia de instalação assistida (Claude Code)

## Regras obrigatórias
1. Leia os READMEs e manifests atuais dos repositórios dos mantenedores antes de executar qualquer coisa.
2. Mostre ao usuário o que será instalado e em qual escopo antes de executar.
3. Não solicite, leia, imprima, armazene ou envie tokens, senhas, cookies, chaves de API ou credenciais.
4. Não altere endpoints, autenticação, proxy, shell startup, permissões ou variáveis de ambiente sem explicar e obter autorização.
5. Não use scripts remotos sem inspeção nem comandos destrutivos.
6. Não instale Claude Setup: a captura mostra apenas o texto truncado '/plugin claude-co', insuficiente para identificar um projeto.
7. Não faça compras, trials com pagamento, associação de cartão ou configuração de provedores pagos.
8. Se o ambiente não tiver terminal Claude Code, explique o que falta. Não finja que instalou no Android.
9. Após cada instalação, valide-a. Se falhar, pare e explique.

## Ferramentas

### OmniRoute
Fonte: https://github.com/cheaper-inference/OmniRoute
É um gateway de modelos/serviços, não um plugin nativo. Revise a instalação atual e requisitos oficiais. Não configure contas de provedores, credenciais, endpoints externos ou fallback sem autorização separada.

### claude-mem
Fonte: https://github.com/thedotmack/claude-mem
Tem instalador próprio e pode abrir navegador para configurar opções. Revise opções atuais. Não selecione observer, não inicie trial, não forneça email e não configure analytics ou provedor online. Prefira opções locais/offline documentadas. Pare se houver escolhas que exijam o usuário.

### Headroom
Fonte: https://github.com/riicodespretty/headroom-claude-plugin
O README documenta instalação via marketplace e dependência local. O plugin inicia proxy e altera ANTHROPIC_BASE_URL nas configurações do Claude Code. Não instale nem ative até mostrar essa alteração e obter confirmação explícita. Não redirecione tráfego por conta própria.

### Claude Setup
Não identificado. Não instalar com base apenas no fragmento '/plugin claude-co'.

### Task Observer
Fonte: https://github.com/danielgruederich/task-observer
O README documenta instalação via marketplace. Confirme versão mínima e revise código/manifest. Escolha escopo de projeto, salvo autorização para instalação global.

## Relatório final
Informe o que foi instalado e o que ficou pendente, versões/fontes consultadas, escopo, testes, configurações alteradas e passos manuais. Nunca declare sucesso sem confirmação do ambiente.
