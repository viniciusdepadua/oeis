# A157791 de 201 a 219

O primeiro 7 ocorre em **203**. Os termos em 201 e 202 valem 6. Todos os termos de 203 a 219 valem 7, seguidos pelo 7 já conhecido em 220.

Os seis observadores (1,2), (2,1), (1,5), (1,13), (78,1), (1,84) cobrem o quadrado de lado 202. No de lado 203, o único ponto oculto para esse conjunto é (106,203). A testemunha de sete publicada para 220 cabe já no quadrado de lado 201 e cobre o de lado 219.

O certificado pode ser conferido com apenas dois pontos adicionais depois da enumeração no quadrado de lado 201. Dos 680 conjuntos sobreviventes, **454 não veem (106,203)** e **226 não veem (203,106)**. Cada conjunto falha em exatamente um desses dois pontos. Como ambos pertencem a todo quadrado de lado pelo menos 203, isso exclui seis até 219 inclusive, mesmo tendo admitido desde o início todos os candidatos até 219.

## Exclusão de seis

1. Qualquer cobertura vê (1,1). Entre os candidatos nas duas bordas, apenas (1,1), (1,2) e (2,1) veem esse ponto, contando a visibilidade do próprio observador. Enumeramos conjuntos com a âncora (1,1) e conjuntos sem o canto com a âncora (1,2). A reflexão na diagonal cobre o caso restante.
2. Consideramos todos os 437 candidatos do lado 219, mesmo ao testar o quadrado de lado 201. Para as duas âncoras, a enumeração percorre respectivamente C(436,5) e C(435,5) conjuntos. A indexação começa em zero com (1,1) e continua com (1,i), (i,1) para i de 2 a 219.
3. Para cada âncora, em cada posição da máscara representamos um ponto do quadrado de lado 201 oculto à âncora. O bit de um candidato vale um se o MDC das diferenças de coordenadas é maior que um. Um bit na interseção das cinco máscaras fornece um ponto oculto aos seis. Ordenamos primeiro os pontos ocultos para mais candidatos. As quatro primeiras palavras das máscaras ocupam memória contígua por palavra, permitindo filtrar blocos de 16 candidatos. Só os sobreviventes passam pela interseção das palavras restantes. Os bits de preenchimento são zero.
4. O arquivo `core.txt` registra toda sextupla com interseção vazia e a contagem por âncora e maior índice. O verificador compara cada contagem com seu coeficiente binomial e confere por MDC os 680 conjuntos que cobrem o quadrado de lado 201. Para cada conjunto, estende a cobertura borda a borda até o primeiro ponto oculto. O intervalo válido começa quando todos os observadores já pertencem ao quadrado e termina antes da primeira falha. Isso inclui configurações que só se tornam permitidas em lados maiores.
5. Para 201 e 202 há 493 conjuntos registrados válidos em cada lado. Essa contagem usa a convenção das âncoras acima e pode incluir pares refletidos. Para cada lado de 203 a 219 a contagem é zero. Uma cobertura menor poderia ser completada até seis observadores distintos.
6. Para excluir cinco em 201 e 202, removemos cada um dos seis observadores de cada cobertura válida e procuramos um ponto oculto no menor lado válido. Qualquer cobertura de cinco poderia ser aumentada até seis e apareceria nesse teste, eventualmente após reflexão. Além disso, a implementação anterior de cinco observadores foi executada com a exclusão certificada até 200 como base. Ela rejeitou **4.224.292.401** conjuntos adicionais. O resultado está em `five.json`.

## Reprodução

O programa C++ recebe o lado do quadrado a cobrir e o maior lado permitido para os candidatos. O registro pode mudar de ordem com o escalonamento das threads. O resumo Python é determinístico.

```sh
g++ -O3 -march=native -std=c++17 -fopenmp range.cpp -o /tmp/a157791-range
OMP_NUM_THREADS=4 /tmp/a157791-range 201 219 > core.txt
python3 verify.py > reproduced.json
diff -u result.json reproduced.json
```

Os testes menores comparam o conjunto completo de sobreviventes com uma enumeração direta em Python. O segundo percorre também palavras além das quatro do filtro inicial.

```sh
/tmp/a157791-range 4 7 > /tmp/small.log
python3 verify.py /tmp/small.log 4 7
/tmp/a157791-range 40 9 > /tmp/tail.log
python3 verify.py /tmp/tail.log 40 9
```

O cálculo adicional de cinco usa o fonte do repositório original na revisão `abce5ac`.

```sh
g++ -O3 -std=c++17 ../extension191-200/prefix_five.cpp -o /tmp/a157791-five
/tmp/a157791-five 201 202 200
```

A exclusão completa de seis tem uma implementação exaustiva. O verificador Python confere os sobreviventes, seus intervalos e as contagens. A enumeração independente por MDC de todos os candidatos foi executada nos testes menores.
