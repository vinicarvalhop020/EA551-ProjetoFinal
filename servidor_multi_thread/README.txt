#Compilacao

O pacote consta com um Makefile, após mudança de web_path, a compilação do servidor será realizada por esse make:
    - Para compilar basta digitar "make" no terminal dentro do diretorio que contem os arquivos do servidor
    - Sera gerado varios arquivos objetos e um arquivo executavel chamado servidor_multithread, sendo esse o servidor compilado e podendo ser executado com ./servidor_multithread

    - Para desfazer (deletar os arquivos criados durante a compilação) basta digitar, make clean que esses serão apagados

#execucao

A função main.c pede que seja passado dois argumentos, sendo esses o diretorio em que o servidor devera ser executado, onde estao os arquivos de fato.
O segundo argumento é o numero maximo de threads que o servidor ira suportar

**Formato:**
./servidor_multipoll <caminho_do_webspace> <max_threads>

**Exemplo:**
$ ./servidor_multipoll /home/vinicarvalhop/meu-webspace 16

O servidor será iniciado e começará a escutar na porta 8080.
O arquivo de log será criado como `log.txt` no mesmo diretório.

## do Ambiente de Teste 

Para que os testes de acesso negado (HTTP 403 Forbidden) funcionem, o `webspace` contém arquivos e diretórios que devem ter suas permissões removidas.
Após descompactar o `webspace.zip`, por favor, execute os seguintes comandos no terminal dentro da pasta `meu-webspace` para replicar o ambiente de teste:

   $ chmod 000 <caminho_do_webspace>/dir1/texto2.html
   $ chmod 000 <caminho_do_webspace>/dir2
