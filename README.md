# Pacote de ferramentas para Claude Code

Este branch foi preparado como um pacote limpo de instalação e verificação. Ele não contém cópias dos projetos de terceiros: Claude Code deve obter cada ferramenta diretamente do repositório oficial do respetivo mantenedor.

## Itens identificados nas imagens

| Item | Projeto | Situação |
|---|---|---|
| OmniRoute | https://github.com/cheaper-inference/OmniRoute | Gateway independente; não é plugin Claude Code |
| claude-mem | https://github.com/thedotmack/claude-mem | Ferramenta de memória com instalador próprio |
| Headroom | https://github.com/riicodespretty/headroom-claude-plugin | Plugin de terceiros; altera endpoint local da API |
| Claude Setup | Não identificável com segurança pela captura | Pendente; não instalar por suposição |
| Task Observer | https://github.com/danielgruederich/task-observer | Mod/plugin Claude Code |

Leia INSTALL-CLAUDE.md antes de executar. Use manifest.json como inventário. O prompt pronto para Claude está em CLAUDE-PROMPT.md.

## Importante
- Este repositório não instala nada sozinho. Ele orienta Claude Code a revisar e instalar no ambiente em que Claude Code estiver rodando.
- O branch main do Everest foi preservado. Este branch tem uma árvore nova e limpa.
- Não coloque chaves, senhas, cookies, tokens ou dados pessoais neste repositório.
- Não torne o repositório público só para compartilhar. Se Claude Code não conseguir ler um repositório privado, conecte/autorize GitHub na plataforma.
- Não instale Claude Setup até identificar o projeto exato.
- Não inicie trials pagos, cobranças ou provedores externos sem revisão e autorização explícita.
- Plugins Claude Code não se tornam plugins ChatGPT. ChatGPT usa integrações próprias; este pacote não os instala no ChatGPT.

## Fontes
- https://github.com/cheaper-inference/OmniRoute
- https://github.com/thedotmack/claude-mem
- https://github.com/riicodespretty/headroom-claude-plugin
- https://github.com/danielgruederich/task-observer
