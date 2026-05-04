# Sistema de Gerenciamento de Biblioteca em C

Este repositório contém o código-fonte desenvolvido para a atividade MAPA da disciplina de **Linguagem e Técnicas de Programação**, entregue em 07/12/2025.

## 💻 Sobre o Projeto
O sistema é uma aplicação de console desenvolvida em **C** com o objetivo de facilitar o controle de livros, usuários e empréstimos em ambientes acadêmicos. O projeto acadêmico foca em aplicar conceitos fundamentais de lógica de programação, estruturação de código e manipulação de arquivos (persistência de dados).

## ⚙️ Funcionalidades
O sistema opera através de um menu interativo e realiza salvamento contínuo das operações. Suas principais funções são:

- **📚 Gestão de Livros:** Cadastro completo (título, autor, ano, estoque), listagem em tabela, pesquisa avançada (por filtros) e geração de relatório dos livros mais emprestados.
- **👥 Gestão de Usuários:** Cadastro de leitores com matrícula, curso e telefone, além de busca facilitada por número de matrícula ou parte do nome.
- **🔄 Gestão de Empréstimos:** Controle automático de retiradas (com cálculo de prazo de 7 dias), devoluções com baixa no estoque, renovações e relatório de devoluções em atraso.
- **💾 Persistência e Backup Automático:** Os dados não se perdem ao fechar o programa. Eles são salvos em arquivos `.txt` (`livros.txt`, `usuarios.txt`, `emprestimos.txt`) formatados em CSV. O sistema também gera backups automáticos em uma pasta dedicada.

## 🛠️ Tecnologias e Ferramentas
- **Linguagem:** C
- **IDE Utilizada:** CLion (também compatível com VS Code, Code::Blocks, etc.)
- **Compilador:** GCC / MinGW

## 🚀 Como executar
1. Clone este repositório:
   `git clone https://github.com/LopesJosimar/sistema-biblioteca-c.git`
2. Compile o arquivo `biblioteca.c` usando um compilador C:
   `gcc biblioteca.c -o biblioteca`
3. Execute o programa gerado:
   `./biblioteca` (ou `biblioteca.exe` no Windows)

---
*Projeto desenvolvido para fins acadêmicos.*
